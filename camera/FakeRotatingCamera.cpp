/*
 * Copyright (C) 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define FAILURE_DEBUG_PREFIX "FakeRotatingCamera"

#include <chrono>

#include <log/log.h>
#include <sync/sync.h>
#include <system/camera_metadata.h>
#include <ui/GraphicBuffer.h>
#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>

#include <libyuv/convert.h>

#include <gralloc_cb_bp.h>
#include <qemu_pipe_bp.h>

#define EGL_EGLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <GLES/gl.h>
#undef GL_GLEXT_PROTOTYPES
#undef EGL_EGLEXT_PROTOTYPES

#include "acircles_pattern_1280_720.h"
#include "converters.h"
#include "debug.h"
#include "FakeRotatingCamera.h"
#include "jpeg.h"
#include "metadata_utils.h"
#include "utils.h"
#include "yuv.h"

namespace android {
namespace hardware {
namespace camera {
namespace provider {
namespace implementation {
namespace hw {

using base::unique_fd;

namespace {

constexpr int kMaxFPS = 30;
constexpr int kMinFPS = 2;
constexpr int64_t kOneSecondNs = 1000000000;

constexpr int64_t kMinFrameDurationNs = kOneSecondNs / kMaxFPS;
constexpr int64_t kMaxFrameDurationNs = kOneSecondNs / kMinFPS;
constexpr int64_t kDefaultFrameDurationNs = kMinFrameDurationNs;

constexpr int64_t kDefaultSensorExposureTimeNs = kOneSecondNs / 100;
constexpr int64_t kMinSensorExposureTimeNs = kDefaultSensorExposureTimeNs;
constexpr int64_t kMaxSensorExposureTimeNs = kDefaultSensorExposureTimeNs;

constexpr int32_t kDefaultJpegQuality = 85;

constexpr GLuint EGL_NO_FRAMEBUFFER = 0;

constexpr BufferUsage usageOr(const BufferUsage a, const BufferUsage b) {
    return static_cast<BufferUsage>(static_cast<uint64_t>(a) | static_cast<uint64_t>(b));
}

constexpr bool usageTest(const BufferUsage a, const BufferUsage b) {
    return (static_cast<uint64_t>(a) & static_cast<uint64_t>(b)) != 0;
}

// TODO
GLuint loadTestPatternTexture() {
    constexpr size_t kTexSize = 8;
    typedef uint16_t PixelT;
    constexpr PixelT kColorA = 16 | (3 << 5) | (20 << 11);
    constexpr PixelT kColorB = 3 | (45 << 5) | (5 << 11);
    std::vector<PixelT> pixels(kTexSize * kTexSize);

    PixelT* pixel = pixels.data();
    for (size_t row = 0; row < kTexSize; ++row) {
        for (size_t col = 0; col < kTexSize; ++col, ++pixel) {
            *pixel = ((row & 1) ^ (col & 1)) ? kColorA : kColorB;
        }
    }

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, kTexSize, kTexSize, 0,
                 GL_RGB, GL_UNSIGNED_SHORT_5_6_5, pixels.data());
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return tex;
}

}  // namespace

FakeRotatingCamera::FakeRotatingCamera(const bool isBackFacing)
        : mIsBackFacing(isBackFacing)
        , mAFStateMachine(200, 1, 2) {}

FakeRotatingCamera::~FakeRotatingCamera() {
    closeImpl(true);
}

std::tuple<PixelFormat, BufferUsage, Dataspace, int32_t>
FakeRotatingCamera::overrideStreamParams(const PixelFormat format,
                                         const BufferUsage usage,
                                         const Dataspace dataspace) const {
    switch (format) {
    case PixelFormat::IMPLEMENTATION_DEFINED:
        if (usageTest(usage, BufferUsage::VIDEO_ENCODER)) {
            return {PixelFormat::YCBCR_420_888,
                    usage, //usageOr(usage, BufferUsage::CAMERA_OUTPUT),
                    Dataspace::JFIF, 8};
        } else {
            return {PixelFormat::RGBA_8888,
                    usage, //usageOr(usage, BufferUsage::CAMERA_OUTPUT),
                    Dataspace::SRGB_LINEAR, 4};
        }

    case PixelFormat::YCBCR_420_888:
        return {PixelFormat::YCBCR_420_888,
                usage, //usageOr(usage, BufferUsage::CAMERA_OUTPUT),
                Dataspace::JFIF,
                (usageTest(usage, BufferUsage::VIDEO_ENCODER) ? 8 : 4)};

    case PixelFormat::RGBA_8888:
        return {PixelFormat::RGBA_8888,
                usage, //usageOr(usage, BufferUsage::CAMERA_OUTPUT),
                Dataspace::SRGB_LINEAR, 4};

    case PixelFormat::BLOB:
        switch (dataspace) {
        case Dataspace::JFIF:
            return {PixelFormat::BLOB,
                    usage, // BufferUsage::CAMERA_OUTPUT,
                    Dataspace::JFIF, 4};  // JPEG
        default:
            return {format, usage, dataspace, FAILURE(kErrorBadDataspace)};
        }

    default:
        return {format, usage, dataspace, FAILURE(kErrorBadFormat)};
    }
}

bool FakeRotatingCamera::configure(const CameraMetadata& sessionParams,
                                   size_t nStreams,
                                   const Stream* streams,
                                   const HalStream* halStreams) {
    applyMetadata(sessionParams);

    closeImpl(false);

    if (!mQemuChannel.ok()) {
        static const char kPipeName[] = "FakeRotatingCameraSensor";
        mQemuChannel.reset(qemu_pipe_open_ns(NULL, kPipeName, O_RDWR));
        if (!mQemuChannel.ok()) {
            return FAILURE(false);
        }
    }

    if (mEglContext == EGL_NO_CONTEXT) {
        LOG_ALWAYS_FATAL_IF(mEglDisplay != EGL_NO_DISPLAY);

        const EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (display == EGL_NO_DISPLAY) {
            return FAILURE(false);
        }

        EGLint major, minor;
        if (!eglInitialize(display, &major, &minor)) {
            return FAILURE(false);
        }
        
        ALOGD("%s:%s:%d: Initialized EGL, version %d.%d",
              "FakeRotatingCamera", __func__, __LINE__,
              static_cast<int>(major), static_cast<int>(minor));

        static const EGLint configAttrs[] = {
            EGL_SURFACE_TYPE,       EGL_PBUFFER_BIT,
            EGL_RED_SIZE,           8,
            EGL_GREEN_SIZE,         8,
            EGL_BLUE_SIZE,          8,
            EGL_ALPHA_SIZE,         8,
            EGL_CONFIG_CAVEAT,      EGL_NONE,
            EGL_NONE
        };

        EGLint numConfigs = 1;
        EGLConfig config = EGL_NO_CONFIG_KHR;
        if (!eglChooseConfig(display, configAttrs, &config, 1, &numConfigs) ||
                (config == EGL_NO_CONFIG_KHR) || (numConfigs != 1)) {
            eglTerminate(display);
            return FAILURE(false);
        }

        static const EGLint contextAttrs[] = {
            EGL_NONE
        };

        const EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttrs);
        if (context == EGL_NO_CONTEXT) {
            eglTerminate(display);
            return FAILURE(false);
        }

        mEglDisplay = display;
        mEglConfig = config;
        mEglContext = context;
    }

    mStreamInfoCache.clear();
    Rect<uint16_t> surfaceSize(0, 0);

    for (; nStreams > 0; --nStreams, ++streams, ++halStreams) {
        const int32_t id = streams->id;
        LOG_ALWAYS_FATAL_IF(halStreams->id != id);
        StreamInfo& si = mStreamInfoCache[id];
        si.pixelFormat = halStreams->overrideFormat;
        si.blobBufferSize = streams->bufferSize;
        si.size.width = streams->width;
        if (si.size.width > surfaceSize.width) {
            surfaceSize.width = si.size.width;
        }

        si.size.height = streams->height;
        if (si.size.height > surfaceSize.height) {
            surfaceSize.height = si.size.height;
        }
    }

    const EGLint surfaceAttrs[] = {
        EGL_WIDTH,  surfaceSize.width,
        EGL_HEIGHT, surfaceSize.height,
        EGL_NONE
    };
    mEglSurface = eglCreatePbufferSurface(mEglDisplay, mEglConfig, surfaceAttrs);
    if (mEglSurface == EGL_NO_SURFACE) {
        return FAILURE(false);
    }

    if (!eglMakeCurrent(mEglDisplay, mEglSurface, mEglSurface, mEglContext)) {
        eglDestroySurface(mEglDisplay, mEglSurface);
        mEglSurface = EGL_NO_SURFACE;
        return FAILURE(false);
    }

    mTestPatternTexture = loadTestPatternTexture();
    if (!mTestPatternTexture) {
        eglDestroySurface(mEglDisplay, mEglSurface);
        mEglSurface = EGL_NO_SURFACE;
        eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        return FAILURE(false);
    }

    eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

    mImageBuffer.reset(new uint32_t[surfaceSize.area()]);
    return true;
}

void FakeRotatingCamera::closeImpl(const bool everything) {
    if (mTestPatternTexture != EGL_NO_TEXTURE) {
        LOG_ALWAYS_FATAL_IF(mEglSurface == EGL_NO_SURFACE);
        LOG_ALWAYS_FATAL_IF(mEglContext == EGL_NO_CONTEXT);
        LOG_ALWAYS_FATAL_IF(mEglDisplay == EGL_NO_DISPLAY);

        mImageBuffer.reset();

        eglMakeCurrent(mEglDisplay, mEglSurface, mEglSurface, mEglContext);
        glDeleteTextures(1, &mTestPatternTexture);
        mTestPatternTexture = EGL_NO_TEXTURE;
        eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

        eglDestroySurface(mEglDisplay, mEglSurface);
        mEglSurface = EGL_NO_SURFACE;
    }

    if (everything) {
        if (mEglContext != EGL_NO_CONTEXT) {
            LOG_ALWAYS_FATAL_IF(mEglDisplay == EGL_NO_DISPLAY);

            eglDestroyContext(mEglDisplay, mEglContext);
            mEglContext = EGL_NO_CONTEXT;
            mEglConfig = EGL_NO_CONFIG_KHR;
            eglTerminate(mEglDisplay);
            mEglDisplay = EGL_NO_DISPLAY;
        }

        mQemuChannel.reset();
    }
}

void FakeRotatingCamera::close() {
    closeImpl(true);
}

std::tuple<int64_t, CameraMetadata,
           std::vector<StreamBuffer>, std::vector<DelayedStreamBuffer>>
FakeRotatingCamera::processCaptureRequest(CameraMetadata metadataUpdate,
                                          Span<CachedStreamBuffer*> csbs) {
    CameraMetadata resultMetadata = metadataUpdate.metadata.empty() ?
        updateCaptureResultMetadata() :
        applyMetadata(std::move(metadataUpdate));

    const size_t csbsSize = csbs.size();
    std::vector<StreamBuffer> outputBuffers;
    std::vector<DelayedStreamBuffer> delayedOutputBuffers;
    outputBuffers.reserve(csbsSize);

    SensorValues sensorValues;
    if (!readSensors(&sensorValues)) {
        for (size_t i = 0; i < csbsSize; ++i) {
            CachedStreamBuffer* csb = csbs[i];
            LOG_ALWAYS_FATAL_IF(!csb);  // otherwise mNumBuffersInFlight will be hard
            outputBuffers.push_back(csb->finish(false));
        }

        return make_tuple(FAILURE(-1),
                          std::move(resultMetadata), std::move(outputBuffers),
                          std::move(delayedOutputBuffers));
    }

    if (!eglMakeCurrent(mEglDisplay, mEglSurface, mEglSurface, mEglContext)) {
        for (size_t i = 0; i < csbsSize; ++i) {
            CachedStreamBuffer* csb = csbs[i];
            LOG_ALWAYS_FATAL_IF(!csb);  // otherwise mNumBuffersInFlight will be hard
            outputBuffers.push_back(csb->finish(false));
        }

        return make_tuple(FAILURE(-1),
                          std::move(resultMetadata), std::move(outputBuffers),
                          std::move(delayedOutputBuffers));
    }

    for (size_t i = 0; i < csbsSize; ++i) {
        CachedStreamBuffer* csb = csbs[i];
        LOG_ALWAYS_FATAL_IF(!csb);  // otherwise mNumBuffersInFlight will be hard

        const StreamInfo* si = csb->getStreamInfo<StreamInfo>();
        if (!si) {
            const auto sii = mStreamInfoCache.find(csb->getStreamId());
            if (sii == mStreamInfoCache.end()) {
                ALOGE("%s:%d could not find stream=%d in the cache",
                      __func__, __LINE__, csb->getStreamId());
            } else {
                si = &sii->second;
                csb->setStreamInfo(si);
            }
        }

        if (si) {
            captureFrame(*si, sensorValues, csb, &outputBuffers, &delayedOutputBuffers);
        } else {
            outputBuffers.push_back(csb->finish(false));
        }
    }

    eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

    return make_tuple(mFrameDurationNs,
                      std::move(resultMetadata), std::move(outputBuffers),
                      std::move(delayedOutputBuffers));
}

void FakeRotatingCamera::captureFrame(const StreamInfo& si,
                                      const SensorValues& sensorValues,
                                      CachedStreamBuffer* csb,
                                      std::vector<StreamBuffer>* outputBuffers,
                                      std::vector<DelayedStreamBuffer>* delayedOutputBuffers) const {
    switch (si.pixelFormat) {
    case PixelFormat::RGBA_8888:
        outputBuffers->push_back(csb->finish(captureFrameRGBA(si.size, sensorValues, csb)));
        break;

    case PixelFormat::YCBCR_420_888:
        outputBuffers->push_back(csb->finish(captureFrameYUV(si.size, sensorValues, csb)));
        break;

    case PixelFormat::BLOB:
        delayedOutputBuffers->push_back(captureFrameJpeg(si, sensorValues, csb));
        break;

    default:
        ALOGE("%s:%s:%d: unexpected pixelFormat=0x%" PRIx32,
              "FakeRotatingCamera", __func__, __LINE__,
              static_cast<uint32_t>(si.pixelFormat));
        outputBuffers->push_back(csb->finish(false));
        break;
    }
}

bool FakeRotatingCamera::captureFrameRGBA(const Rect<uint16_t> imageSize,
                                          const SensorValues& sensorValues,
                                          CachedStreamBuffer* csb) const {
    if (!csb->waitAcquireFence(mFrameDurationNs / 2000000)) {
        return FAILURE(false);
    }

    drawScene(imageSize, sensorValues);

    const native_handle_t* dstBuffer = csb->getBuffer();
    void* mem = nullptr;
    if (GraphicBufferMapper::get().lock(
            dstBuffer, static_cast<uint32_t>(BufferUsage::CPU_WRITE_OFTEN),
            {imageSize.width, imageSize.height}, &mem) != NO_ERROR) {
        return FAILURE(false);
    }
    glReadPixels(0, 0, imageSize.width, imageSize.height,
                 GL_RGBA, GL_UNSIGNED_BYTE, mem);
    LOG_ALWAYS_FATAL_IF(GraphicBufferMapper::get().unlock(dstBuffer) != NO_ERROR);

    return true;
}

bool FakeRotatingCamera::captureFrameYUV(const Rect<uint16_t> imageSize,
                                         const SensorValues& sensorValues,
                                         CachedStreamBuffer* csb) const {
    if (!csb->waitAcquireFence(mFrameDurationNs / 2000000)) {
        return FAILURE(false);
    }

    LOG_ALWAYS_FATAL_IF(!mImageBuffer);

    drawScene(imageSize, sensorValues);
    glReadPixels(0, 0, imageSize.width, imageSize.height,
                 GL_RGBA, GL_UNSIGNED_BYTE, mImageBuffer.get());

    const native_handle_t* dstBuffer = csb->getBuffer();
    android_ycbcr imageYcbcr;
    if (GraphicBufferMapper::get().lockYCbCr(
            dstBuffer, static_cast<uint32_t>(BufferUsage::CPU_WRITE_OFTEN),
            {imageSize.width, imageSize.height}, &imageYcbcr) != NO_ERROR) {
        return FAILURE(false);
    }

    bool success;
    if (imageYcbcr.chroma_step == 1) {
        success = (libyuv::ABGRToI420(
            reinterpret_cast<const uint8_t*>(mImageBuffer.get()), imageSize.width,
            static_cast<uint8_t*>(imageYcbcr.y), imageYcbcr.ystride,
            static_cast<uint8_t*>(imageYcbcr.cb), imageYcbcr.cstride,
            static_cast<uint8_t*>(imageYcbcr.cr), imageYcbcr.cstride,
            imageSize.width, imageSize.height) == 0);
    } else {
        // `libyuv::ABGRToI420` is about 5 times faster than `conv::rgba2yuv`
        // but `conv::rgba2yuv` supports arbitrary `chroma_step`.
        success = conv::rgba2yuv(imageSize.width, imageSize.height,
                                 mImageBuffer.get(), imageYcbcr);
    }

    LOG_ALWAYS_FATAL_IF(GraphicBufferMapper::get().unlock(dstBuffer) != NO_ERROR);

    return success;
}

DelayedStreamBuffer FakeRotatingCamera::captureFrameJpeg(const StreamInfo& si,
                                                         const SensorValues& sensorValues,
                                                         CachedStreamBuffer* csb) const {
    const auto imageSize = si.size;
    drawScene(imageSize, sensorValues);
    glReadPixels(0, 0, imageSize.width, imageSize.height,
                 GL_RGBA, GL_UNSIGNED_BYTE, mImageBuffer.get());

    // we convert to YUV here is because RGBA uses 4bytes per pixel while
    // YUV uses 1.5bytes and `glReadPixels` takes 10x more time than
    // `libyuv::RGBAToI420`
    std::vector<uint8_t> yuvData(yuv::NV21size(imageSize.width,
                                               imageSize.height));
    const android_ycbcr imageYcbcr =
        yuv::NV21init(imageSize.width, imageSize.height, yuvData.data());
    const bool success = (libyuv::RGBAToI420(
        reinterpret_cast<const uint8_t*>(mImageBuffer.get()), imageSize.width,
        static_cast<uint8_t*>(imageYcbcr.y), imageYcbcr.ystride,
        static_cast<uint8_t*>(imageYcbcr.cr), imageYcbcr.cstride,
        static_cast<uint8_t*>(imageYcbcr.cb), imageYcbcr.cstride,
        imageSize.width, imageSize.height) == 0);

    if (success) {
        const uint32_t jpegBufferSize = si.blobBufferSize;
        const int64_t frameDurationNs = mFrameDurationNs;
        CameraMetadata metadata = mCaptureResultMetadata;

        return [csb, imageSize, yuvData = std::move(yuvData), imageYcbcr,
                metadata = std::move(metadata), jpegBufferSize,
                frameDurationNs](const bool ok) -> StreamBuffer {
            if (ok && csb->waitAcquireFence(frameDurationNs / 1000000)) {
                return compressJpeg(imageSize, imageYcbcr, metadata, csb,
                                    jpegBufferSize);
            } else {
                return csb->finish(false);
            }
        };
    } else {
        return [csb](const bool ok) -> StreamBuffer {
            return csb->finish(false);
        };
    }
}

void FakeRotatingCamera::drawScene(const Rect<uint16_t> imageSize,
                                   const SensorValues& sensorValues) const {
    glViewport(0, 0, imageSize.width, imageSize.height);
    glDisable(GL_DITHER);
    glEnable(GL_CULL_FACE);
    glClearColor(.5, .2, 1, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);
    glFinish();
}

bool FakeRotatingCamera::readSensors(SensorValues* vals) {
    static const char kReadCommand[] = "get";

    uint32_t len = sizeof(kReadCommand);
    if (qemu_pipe_write_fully(mQemuChannel.get(), &len, sizeof(len))) {
        return FAILURE(false);
    }
    if (qemu_pipe_write_fully(mQemuChannel.get(), &kReadCommand[0], sizeof(kReadCommand))) {
        return FAILURE(false);
    }
    if (qemu_pipe_read_fully(mQemuChannel.get(), &len, sizeof(len))) {
        return FAILURE(false);
    }
    if (len != sizeof(*vals)) {
        return FAILURE(false);
    }
    if (qemu_pipe_read_fully(mQemuChannel.get(), vals, len)) {
        return FAILURE(false);
    }

    return true;
}

CameraMetadata FakeRotatingCamera::applyMetadata(const CameraMetadata& metadata) {
    const camera_metadata_t* const raw =
        reinterpret_cast<const camera_metadata_t*>(metadata.metadata.data());
    camera_metadata_ro_entry_t entry;

    if (find_camera_metadata_ro_entry(raw, ANDROID_SENSOR_FRAME_DURATION, &entry)) {
        mFrameDurationNs = kDefaultFrameDurationNs;
    } else {
        mFrameDurationNs = entry.data.i64[0];
    }

    const camera_metadata_enum_android_control_af_mode_t afMode =
        find_camera_metadata_ro_entry(raw, ANDROID_CONTROL_AF_MODE, &entry) ?
            ANDROID_CONTROL_AF_MODE_OFF :
            static_cast<camera_metadata_enum_android_control_af_mode_t>(entry.data.i32[0]);

    const camera_metadata_enum_android_control_af_trigger_t afTrigger =
        find_camera_metadata_ro_entry(raw, ANDROID_CONTROL_AF_TRIGGER, &entry) ?
            ANDROID_CONTROL_AF_TRIGGER_IDLE :
            static_cast<camera_metadata_enum_android_control_af_trigger_t>(entry.data.i32[0]);

    const auto af = mAFStateMachine(afMode, afTrigger);

    CameraMetadataMap m = parseCameraMetadataMap(metadata);

    m[ANDROID_CONTROL_AE_STATE] = ANDROID_CONTROL_AE_STATE_CONVERGED;
    m[ANDROID_CONTROL_AF_STATE] = af.first;
    m[ANDROID_CONTROL_AWB_STATE] = ANDROID_CONTROL_AWB_STATE_CONVERGED;
    m[ANDROID_FLASH_STATE] = ANDROID_FLASH_STATE_UNAVAILABLE;
    m[ANDROID_LENS_APERTURE] = getDefaultAperture();
    m[ANDROID_LENS_FOCUS_DISTANCE] = af.second;
    m[ANDROID_LENS_STATE] = ANDROID_LENS_STATE_STATIONARY;
    m[ANDROID_REQUEST_PIPELINE_DEPTH] = uint8_t(4);
    m[ANDROID_SENSOR_FRAME_DURATION] = mFrameDurationNs;
    m[ANDROID_SENSOR_EXPOSURE_TIME] = kDefaultSensorExposureTimeNs;
    m[ANDROID_SENSOR_SENSITIVITY] = getDefaultSensorSensitivity();
    m[ANDROID_SENSOR_TIMESTAMP] = int64_t(0);
    m[ANDROID_SENSOR_ROLLING_SHUTTER_SKEW] = kMinSensorExposureTimeNs;
    m[ANDROID_STATISTICS_SCENE_FLICKER] = ANDROID_STATISTICS_SCENE_FLICKER_NONE;

    std::optional<CameraMetadata> maybeSerialized =
        serializeCameraMetadataMap(m);

    if (maybeSerialized) {
        mCaptureResultMetadata = std::move(maybeSerialized.value());
    }

    {   // reset ANDROID_CONTROL_AF_TRIGGER to IDLE
        camera_metadata_t* const raw =
            reinterpret_cast<camera_metadata_t*>(mCaptureResultMetadata.metadata.data());

        camera_metadata_ro_entry_t entry;
        const auto newTriggerValue = ANDROID_CONTROL_AF_TRIGGER_IDLE;

        if (find_camera_metadata_ro_entry(raw, ANDROID_CONTROL_AF_TRIGGER, &entry)) {
            return mCaptureResultMetadata;
        } else if (entry.data.i32[0] == newTriggerValue) {
            return mCaptureResultMetadata;
        } else {
            CameraMetadata result = mCaptureResultMetadata;

            if (update_camera_metadata_entry(raw, entry.index, &newTriggerValue, 1, nullptr)) {
                ALOGW("%s:%d: update_camera_metadata_entry(ANDROID_CONTROL_AF_TRIGGER) "
                      "failed", __func__, __LINE__);
            }

            return result;
        }
    }
}

CameraMetadata FakeRotatingCamera::updateCaptureResultMetadata() {
    camera_metadata_t* const raw =
        reinterpret_cast<camera_metadata_t*>(mCaptureResultMetadata.metadata.data());

    const auto af = mAFStateMachine();

    camera_metadata_ro_entry_t entry;

    if (find_camera_metadata_ro_entry(raw, ANDROID_CONTROL_AF_STATE, &entry)) {
        ALOGW("%s:%d: find_camera_metadata_ro_entry(ANDROID_CONTROL_AF_STATE) failed",
              __func__, __LINE__);
    } else if (update_camera_metadata_entry(raw, entry.index, &af.first, 1, nullptr)) {
        ALOGW("%s:%d: update_camera_metadata_entry(ANDROID_CONTROL_AF_STATE) failed",
              __func__, __LINE__);
    }

    if (find_camera_metadata_ro_entry(raw, ANDROID_LENS_FOCUS_DISTANCE, &entry)) {
        ALOGW("%s:%d: find_camera_metadata_ro_entry(ANDROID_LENS_FOCUS_DISTANCE) failed",
              __func__, __LINE__);
    } else if (update_camera_metadata_entry(raw, entry.index, &af.second, 1, nullptr)) {
        ALOGW("%s:%d: update_camera_metadata_entry(ANDROID_LENS_FOCUS_DISTANCE) failed",
              __func__, __LINE__);
    }

    return metadataCompact(mCaptureResultMetadata);
}

////////////////////////////////////////////////////////////////////////////////

Span<const std::pair<int32_t, int32_t>> FakeRotatingCamera::getTargetFpsRanges() const {
    static const std::pair<int32_t, int32_t> targetFpsRanges[] = {
        {kMinFPS, kMaxFPS},
        {kMaxFPS, kMaxFPS},
    };

    return targetFpsRanges;
}

Span<const Rect<uint16_t>> FakeRotatingCamera::getAvailableThumbnailSizes() const {
    static const Rect<uint16_t> availableThumbnailSizes[] = {
        {3 * 16 * 2, 4 * 16 * 2},
        {3 * 16 * 1, 4 * 16 * 1},
        {0, 0},
    };

    return availableThumbnailSizes;
}

bool FakeRotatingCamera::isBackFacing() const {
    return mIsBackFacing;
}

std::tuple<int32_t, int32_t, int32_t> FakeRotatingCamera::getMaxNumOutputStreams() const {
    return {
        0,  // raw
        2,  // processed
        1,  // jpeg
    };
}

Span<const PixelFormat> FakeRotatingCamera::getSupportedPixelFormats() const {
    static const PixelFormat supportedPixelFormats[] = {
        PixelFormat::IMPLEMENTATION_DEFINED,
        PixelFormat::YCBCR_420_888,
        PixelFormat::RGBA_8888,
        PixelFormat::BLOB,
    };

    return {supportedPixelFormats};
}

int64_t FakeRotatingCamera::getMinFrameDurationNs() const {
    return kMinFrameDurationNs;
}

Rect<uint16_t> FakeRotatingCamera::getSensorSize() const {
    return {3 * 16 * 26, 4 * 16 * 26};
}

std::pair<int64_t, int64_t> FakeRotatingCamera::getSensorExposureTimeRange() const {
    return {kMinSensorExposureTimeNs, kMaxSensorExposureTimeNs};
}

int64_t FakeRotatingCamera::getSensorMaxFrameDuration() const {
    return kMaxFrameDurationNs;
}

Span<const Rect<uint16_t>> FakeRotatingCamera::getSupportedResolutions() const {
    static const Rect<uint16_t> supportedResolutions[] = {
        {3 * 16 * 26, 4 * 16 * 26},  // 3:4, 2.07MP
        {3 * 16 * 19, 4 * 16 * 19},  // 3:4, 1.11MP
        {3 * 16 * 13, 4 * 16 * 13},  // 3:4, 0.52MP
    };

    return supportedResolutions;
}

std::pair<int32_t, int32_t> FakeRotatingCamera::getDefaultTargetFpsRange(const RequestTemplate tpl) const {
    switch (tpl) {
    case RequestTemplate::PREVIEW:
    case RequestTemplate::VIDEO_RECORD:
    case RequestTemplate::VIDEO_SNAPSHOT:
        return {kMaxFPS, kMaxFPS};

    default:
        return {kMinFPS, kMaxFPS};
    }
}

int64_t FakeRotatingCamera::getDefaultSensorExpTime() const {
    return kDefaultSensorExposureTimeNs;
}

int64_t FakeRotatingCamera::getDefaultSensorFrameDuration() const {
    return kMinFrameDurationNs;
}

}  // namespace hw
}  // namespace implementation
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
