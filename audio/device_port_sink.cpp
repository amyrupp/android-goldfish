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
#include <utils/Timers.h>
#include "device_port_sink.h"
#include "talsa.h"
#include "util.h"

namespace android {
namespace hardware {
namespace audio {
namespace V6_0 {
namespace implementation {

namespace {

struct CapturePositionDevicePortSink : public DevicePortSink {
    explicit CapturePositionDevicePortSink(unsigned sampleRateHz)
            : mSampleRateHz(sampleRateHz)
            , mStartNs(systemTime(SYSTEM_TIME_MONOTONIC)) {}

    Result getPresentationPosition(uint64_t &frames, TimeSpec &ts) const override {
        const nsecs_t nowNs = systemTime(SYSTEM_TIME_MONOTONIC);
        frames = getNowFrames(nowNs);
        ts.tvSec = ns2s(nowNs);
        ts.tvNSec = nowNs - s2ns(ts.tvSec);
        return Result::OK;
    }

    uint64_t getNowFrames(const nsecs_t nowNs) const {
        return uint64_t(mSampleRateHz) * ns2ms(nowNs - mStartNs) / 1000;
    }

protected:
    const unsigned mSampleRateHz;
    const nsecs_t mStartNs;
};

struct TinyalsaSink : public CapturePositionDevicePortSink {
    TinyalsaSink(unsigned pcmCard, unsigned pcmDevice, const AudioConfig &cfg)
            : CapturePositionDevicePortSink(cfg.sampleRateHz)
            , mPcm(talsa::pcmOpen(pcmCard, pcmDevice,
                                  util::countChannels(cfg.channelMask),
                                  cfg.sampleRateHz,
                                  cfg.frameCount,
                                  true /* isOut */)) {}

    int write(const void *data, size_t nBytes) override {
        const int res = ::pcm_write(mPcm.get(), data, nBytes);
        if (res < 0) {
            return res;
        } else if (res == 0) {
            return nBytes;
        } else {
            return res;
        }
    }

    static std::unique_ptr<TinyalsaSink> create(unsigned pcmCard,
                                                unsigned pcmDevice,
                                                const AudioConfig &cfg) {
        auto src = std::make_unique<TinyalsaSink>(pcmCard, pcmDevice, cfg);
        if (src->mPcm) {
            return src;
        } else {
            return nullptr;
        }
    }

private:
    talsa::PcmPtr mPcm;
};

struct NullSink : public CapturePositionDevicePortSink {
    explicit NullSink(const AudioConfig &cfg)
            : CapturePositionDevicePortSink(cfg.sampleRateHz)
            , mNChannels(util::countChannels(cfg.channelMask)) {}

    int write(const void *, size_t nBytes) override {
        return nBytes;
    }

    static std::unique_ptr<NullSink> create(const AudioConfig &cfg) {
        return std::make_unique<NullSink>(cfg);
    }

private:
    const unsigned mNChannels;
};

}  // namespace

std::unique_ptr<DevicePortSink>
DevicePortSink::create(const DeviceAddress &address,
                       const AudioConfig &cfg,
                       const hidl_bitfield<AudioOutputFlag> &flags) {
    (void)flags;

    if (cfg.format != AudioFormat::PCM_16_BIT) {
        ALOGE("%s:%d Only PCM_16_BIT is supported", __func__, __LINE__);
        return nullptr;
    }

    switch (address.device) {
    case AudioDevice::OUT_SPEAKER:
        return TinyalsaSink::create(talsa::kPcmCard, talsa::kPcmDevice, cfg);

    case AudioDevice::OUT_TELEPHONY_TX:
        return NullSink::create(cfg);

    default:
        return nullptr;
    }
}

}  // namespace implementation
}  // namespace V6_0
}  // namespace audio
}  // namespace hardware
}  // namespace android
