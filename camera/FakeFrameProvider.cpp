/*
 * Copyright (C) 2022 The Android Open Source Project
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

#define FAILURE_DEBUG_PREFIX "FakeImageProvider"

#include <memory>
#include <log/log.h>
#include "CameraDetails.h"
#include "list_fake_cameras.h"
#include "debug.h"

namespace android {
namespace hardware {
namespace camera {
namespace provider {
namespace implementation {
namespace hw {
namespace {
const PixelFormat kSupportedFormats[] = {
    PixelFormat::BLOB,
    PixelFormat::IMPLEMENTATION_DEFINED,
    PixelFormat::YCBCR_420_888,
    PixelFormat::RGBA_8888,
};

struct FakeFrameProvider : public FrameProvider {
    FakeFrameProvider(uint16_t width, uint16_t height): mResolution(width, height) {
        ALOGE("FakeImageProvider:%s:%d this=%p", __func__, __LINE__, this);
    }

    ~FakeFrameProvider() {
        ALOGE("FakeImageProvider:%s:%d this=%p", __func__, __LINE__, this);
    }

    Rect<uint16_t> getSensorSize() const override {
        return mResolution;
    }

    Span<const Rect<uint16_t>> getSupportedResolutions() const override {
        return {&mResolution, 1};
    }

    Span<const PixelFormat> getSupportedPixelFormats() const override {
        return {kSupportedFormats};
    }

    std::tuple<PixelFormat, BufferUsage, unsigned> overrideFormatUsage(
            const PixelFormat fmt,
            const BufferUsage usage) const override {
        return {fmt, usage, 1};
    }

    bool start(const Rect<uint16_t> resolution) override {
        ALOGE("FakeImageProvider:%s:%d this=%p resolution={ .width=%u, .height=%u }",
              __func__, __LINE__, this, resolution.width, resolution.height);
        return true;
    }

    void stop() override {
        ALOGE("FakeImageProvider:%s:%d this=%p", __func__, __LINE__, this);
    }

    const Rect<uint16_t> mResolution;
};
}  // namespace

std::vector<CameraDetails> listFakeCameras() {
    CameraDetails details = {
        .frameProviderFactory = [](){ return std::make_unique<FakeFrameProvider>(640, 480); },
        .minFrameDurationNs = 1,
        .stallFrameDurationNs = 20,
        .flashStrengthMaxLevel = 10,
        .flashStrengthDefaultLevel = 5,
        .isBackFacing = true,
        .hasFlash = true,
    };

    return { details };
}

}  // namespace hw
}  // namespace implementation
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
