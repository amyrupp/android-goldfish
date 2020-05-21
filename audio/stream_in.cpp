/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include <log/log.h>
#include <fmq/EventFlag.h>
#include <fmq/MessageQueue.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>
#include "stream_in.h"
#include "deleters.h"
#include "talsa.h"
#include "util.h"

namespace android {
namespace hardware {
namespace audio {
namespace V6_0 {
namespace implementation {

using ::android::hardware::Void;

namespace {

struct ReadThread : public IOThread {
    typedef MessageQueue<IStreamIn::ReadParameters, kSynchronizedReadWrite> CommandMQ;
    typedef MessageQueue<IStreamIn::ReadStatus, kSynchronizedReadWrite> StatusMQ;
    typedef MessageQueue<uint8_t, kSynchronizedReadWrite> DataMQ;

    ReadThread(const unsigned nChannels,
               const size_t sampleRateHz,
               const size_t frameCount,
               const size_t bufferSize)
            : mNChannels(nChannels)
            , mSampleRateHz(sampleRateHz)
            , mFrameCount(frameCount)
            , mCommandMQ(1)
            , mStatusMQ(1)
            , mDataMQ(bufferSize, true /* EventFlag */) {
        if (!mCommandMQ.isValid()) {
            ALOGE("ReadThread: mCommandMQ is invalid");
            return;
        }
        if (!mDataMQ.isValid()) {
            ALOGE("ReadThread: mDataMQ is invalid");
            return;
        }
        if (!mStatusMQ.isValid()) {
            ALOGE("ReadThread: mDataMQ is invalid");
            return;
        }

        status_t status;

        EventFlag* rawEfGroup = nullptr;
        status = EventFlag::createEventFlag(mDataMQ.getEventFlagWord(), &rawEfGroup);
        if (status != OK || !rawEfGroup) {
            ALOGE("WriteThread: rawEfGroup is invalid");
            return;
        } else {
            mEfGroup.reset(rawEfGroup);
        }

        status = run("reader", PRIORITY_URGENT_AUDIO);
        if (status != OK) {
            ALOGW("ReadThread: failed to start the thread: %s", strerror(-status));
        }
    }

    ~ReadThread() {
        LOG_ALWAYS_FATAL_IF(join() != OK);
    }

    EventFlag *getEventFlag() override {
        return mEfGroup.get();
    }

    bool threadLoop() override {
        while (!exitPending()) {
            uint32_t efState = 0;
            mEfGroup->wait(MessageQueueFlagBits::NOT_EMPTY | 0, &efState);
            if (efState & EXIT_REQUEST) {
                return false;
            }

            if (efState & STAND_BY_REQUEST) {
                mPcm.reset();
                mBuffer.reset();
            }

            if (efState & (MessageQueueFlagBits::NOT_EMPTY | 0)) {
                if (!mPcm) {
                    mBuffer.reset(new uint8_t[mDataMQ.getQuantumCount()]);
                    LOG_ALWAYS_FATAL_IF(!mBuffer);

                    mPcm = talsa::pcmOpen(
                        talsa::kPcmCard, talsa::kPcmDevice,
                        mNChannels, mSampleRateHz, mFrameCount,
                        false /* isOut */);
                    LOG_ALWAYS_FATAL_IF(!mPcm);

                    mPos.reset();
                }

                processCommand();
            }
        }

        return false;   // do not restart threadLoop
    }

    void processCommand() {
        IStreamIn::ReadParameters rParameters;

        if (!mCommandMQ.read(&rParameters)) {
            return;  // Nothing to do.
        }

        IStreamIn::ReadStatus rStatus;
        switch (rParameters.command) {
            case IStreamIn::ReadCommand::READ:
                rStatus = doRead(rParameters);
                break;

            case IStreamIn::ReadCommand::GET_CAPTURE_POSITION:
                rStatus = doGetCapturePosition(rParameters);
                break;

            default:
                ALOGE("Unknown read thread command code %d", rParameters.command);
                rStatus.retval = Result::NOT_SUPPORTED;
                break;
        }

        rStatus.replyTo = rParameters.command;

        if (!mStatusMQ.write(&rStatus)) {
            ALOGE("status message queue write failed");
        }

        mEfGroup->wake(MessageQueueFlagBits::NOT_FULL | 0);
    }

    IStreamIn::ReadStatus doRead(const IStreamIn::ReadParameters &rParameters) {
        const size_t bytesToRead = std::min(mDataMQ.availableToWrite(),
                                            static_cast<size_t>(rParameters.params.read));

        IStreamIn::ReadStatus status;
        status.retval = doReadImpl(&mBuffer[0], bytesToRead, status.reply.read);
        if (status.retval == Result::OK) {
            if (mDataMQ.write(&mBuffer[0], status.reply.read)) {
                ALOGW("ReadThread::%s:%d mDataMQ.write failed", __func__, __LINE__);
            }
        }

        return status;
    }

    Result doReadImpl(uint8_t *const data, const size_t toRead, uint64_t &read) {
        const int res = pcm_read(mPcm.get(), data, toRead);
        if (res < 0) {
            memset(data, 0, toRead);
            read = toRead;

            ALOGW("ReadThread::%s:%d pcm_read failed with %s",
                  __func__, __LINE__, strerror(-res));
        } else if (res == 0) {
            read = toRead;
        } else {
            read = res;
        }

        return Result::OK;
    }

    IStreamIn::ReadStatus doGetCapturePosition(const IStreamIn::ReadParameters &rParameters) {
        IStreamIn::ReadStatus status;

        status.retval = Result::OK;
        TimeSpec t;
        mPos.now(mSampleRateHz, status.reply.capturePosition.frames, t);
        status.reply.capturePosition.time = t.tvSec * 1000000000 + t.tvNSec;

        return status;
    }

    const unsigned mNChannels;
    const size_t mSampleRateHz;
    const size_t mFrameCount;
    CommandMQ mCommandMQ;
    StatusMQ mStatusMQ;
    DataMQ mDataMQ;
    std::unique_ptr<EventFlag, deleters::forEventFlag> mEfGroup;
    std::unique_ptr<uint8_t[]> mBuffer;
    talsa::PcmPtr mPcm;
    util::StreamPosition mPos;
};

} // namespace

StreamIn::StreamIn(int32_t ioHandle,
                   const DeviceAddress& device,
                   const AudioConfig& config,
                   hidl_bitfield<AudioInputFlag> flags,
                   const SinkMetadata& sinkMetadata)
    : mBase(ioHandle, device, config, flags)
    , mSinkMetadata(sinkMetadata) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
}

StreamIn::~StreamIn() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
}

Return<uint64_t> StreamIn::getFrameSize() {
    return mBase.getFrameSize();
}

Return<uint64_t> StreamIn::getFrameCount() {
    return mBase.getFrameCount();
}

Return<uint64_t> StreamIn::getBufferSize() {
    return mBase.getBufferSize();
}

Return<uint32_t> StreamIn::getSampleRate() {
    return mBase.getSampleRate();
}

Return<void> StreamIn::getSupportedSampleRates(AudioFormat format,
                                               getSupportedSampleRates_cb _hidl_cb) {
    mBase.getSupportedSampleRates(format, _hidl_cb);
    return Void();
}

Return<Result> StreamIn::setSampleRate(uint32_t sampleRateHz) {
    ALOGE("rkir555 StreamIn::%s:%d sampleRateHz=%u", __func__, __LINE__, sampleRateHz);
    return mBase.setSampleRate(sampleRateHz);
}

Return<hidl_bitfield<AudioChannelMask>> StreamIn::getChannelMask() {
    return mBase.getChannelMask();
}

Return<void> StreamIn::getSupportedChannelMasks(AudioFormat format,
                                                IStream::getSupportedChannelMasks_cb _hidl_cb) {
    (void)format;
    _hidl_cb(Result::OK,
             {util::kSupportedInChannelMask.begin(),
              util::kSupportedInChannelMask.end()});
    return Void();
}

Return<Result> StreamIn::setChannelMask(hidl_bitfield<AudioChannelMask> mask) {
    ALOGE("rkir555 StreamIn::%s:%d mask=%u", __func__, __LINE__, uint32_t(mask));
    return mBase.setChannelMask(mask);
}

Return<AudioFormat> StreamIn::getFormat() {
    return mBase.getFormat();
}

Return<void> StreamIn::getSupportedFormats(getSupportedFormats_cb _hidl_cb) {
    mBase.getSupportedFormats(_hidl_cb);
    return Void();
}

Return<Result> StreamIn::setFormat(AudioFormat format) {
    ALOGE("rkir555 StreamIn::%s:%d format=%d", __func__, __LINE__, int(format));
    return mBase.setFormat(format);
}

Return<void> StreamIn::getAudioProperties(getAudioProperties_cb _hidl_cb) {
    mBase.getAudioProperties(_hidl_cb);
    return Void();
}

Return<Result> StreamIn::addEffect(uint64_t effectId) {
    (void)effectId;
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamIn::removeEffect(uint64_t effectId) {
    (void)effectId;
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamIn::standby() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamIn::getDevices(getDevices_cb _hidl_cb) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    mBase.getDevices(_hidl_cb);
    return Void();
}

Return<Result> StreamIn::setDevices(const hidl_vec<DeviceAddress>& devices) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return mBase.setDevices(devices);
}

Return<void> StreamIn::getParameters(const hidl_vec<ParameterValue>& context,
                                     const hidl_vec<hidl_string>& keys,
                                     getParameters_cb _hidl_cb) {
    (void)context;
    (void)keys;
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::OK, {});
    return Void();
}

Return<Result> StreamIn::setParameters(const hidl_vec<ParameterValue>& context,
                                       const hidl_vec<ParameterValue>& parameters) {
    (void)context;
    (void)parameters;
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Result::OK;
}

Return<Result> StreamIn::setHwAvSync(uint32_t hwAvSync) {
    ALOGE("rkir555 StreamIn::%s:%d hwAvSync=%u", __func__, __LINE__, hwAvSync);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamIn::start() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamIn::stop() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamIn::createMmapBuffer(int32_t minSizeFrames,
                                        createMmapBuffer_cb _hidl_cb) {
    ALOGE("rkir555 StreamIn::%s:%d minSizeFrames=%d", __func__, __LINE__, minSizeFrames);
    _hidl_cb(Result::NOT_SUPPORTED, {});
    return Void();
}

Return<void> StreamIn::getMmapPosition(getMmapPosition_cb _hidl_cb) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, {});
    return Void();
}

Return<Result> StreamIn::close() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamIn::getAudioSource(getAudioSource_cb _hidl_cb) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, {});
    return Void();
}

Return<Result> StreamIn::setGain(float gain) {
    ALOGE("rkir555 StreamIn::%s:%d gain=%f", __func__, __LINE__, gain);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamIn::updateSinkMetadata(const SinkMetadata& sinkMetadata) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return Void();
}

Return<void> StreamIn::prepareForReading(uint32_t frameSize,
                                         uint32_t framesCount,
                                         prepareForReading_cb _hidl_cb) {
    if (mReadThread) {  // INVALID_STATE if the method was already called.
        _hidl_cb(Result::INVALID_STATE, {}, {}, {}, {});
        return Void();
    }

    auto t = std::make_unique<ReadThread>(util::countChannels(mBase.getChannelMask()),
                                          mBase.getSampleRate(),
                                          mBase.getFrameCount(),
                                          frameSize * framesCount);

    if (t->isRunning()) {
        _hidl_cb(Result::OK,
                 *(t->mCommandMQ.getDesc()),
                 *(t->mDataMQ.getDesc()),
                 *(t->mStatusMQ.getDesc()),
                 {.pid = getpid(), .tid = t->getTid()});

        mReadThread = std::move(t);
    } else {
        _hidl_cb(Result::INVALID_ARGUMENTS, {}, {}, {}, {});
    }

    return Void();
}

Return<uint32_t> StreamIn::getInputFramesLost() {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    return 0;
}

Return<void> StreamIn::getCapturePosition(getCapturePosition_cb _hidl_cb) {
    ALOGE("rkir555 StreamIn::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, 0, 0);
    return Void();
}

Return<void> StreamIn::getActiveMicrophones(getActiveMicrophones_cb _hidl_cb) {
    _hidl_cb(Result::OK, {util::getMicrophoneInfo()});
    return Void();
}

Return<Result> StreamIn::setMicrophoneDirection(MicrophoneDirection direction) {
    (void)direction;
    return Result::NOT_SUPPORTED;   // N/A
}

Return<Result> StreamIn::setMicrophoneFieldDimension(float zoom) {
    (void)zoom;
    return Result::NOT_SUPPORTED;   // N/A
}

}  // namespace implementation
}  // namespace V6_0
}  // namespace audio
}  // namespace hardware
}  // namespace android
