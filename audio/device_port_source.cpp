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

#include "device_port_source.h"
#include "talsa.h"
#include "util.h"
#include <cmath>

namespace android {
namespace hardware {
namespace audio {
namespace V6_0 {
namespace implementation {

namespace {

struct TinyalsaSource : public DevicePortSource {
    TinyalsaSource(unsigned pcmCard, unsigned pcmDevice, const AudioConfig &cfg)
            : sampleRateHz(cfg.sampleRateHz)
            , pcm(talsa::pcmOpen(pcmCard, pcmDevice,
                                 util::countChannels(cfg.channelMask),
                                 cfg.sampleRateHz,
                                 cfg.frameCount,
                                 false /* isOut */)) {}

    Result getCapturePosition(uint64_t &frames, uint64_t &time) const override {
        nsecs_t t = 0;
        pos.now(sampleRateHz, frames, t);
        time = t;
        return Result::OK;
    }

    int read(void *data, size_t toReadBytes) override {
        const int res = ::pcm_read(pcm.get(), data, toReadBytes);
        if (res < 0) {
            return res;
        } else if (res == 0) {
            pos.addFrames(::pcm_bytes_to_frames(pcm.get(), toReadBytes));
            return toReadBytes;
        } else {
            pos.addFrames(::pcm_bytes_to_frames(pcm.get(), res));
            return res;
        }
    }

    static std::unique_ptr<TinyalsaSource> create(unsigned pcmCard,
                                                  unsigned pcmDevice,
                                                  const AudioConfig &cfg) {
        auto src = std::make_unique<TinyalsaSource>(pcmCard, pcmDevice, cfg);
        if (src->pcm) {
            return src;
        } else {
            return nullptr;
        }
    }

    const uint32_t sampleRateHz;
    util::StreamPosition pos;
    talsa::PcmPtr pcm;
};

template <class G> struct GeneratedSource : public DevicePortSource {
    GeneratedSource(const AudioConfig &cfg, G generator)
            : mSampleRateHz(cfg.sampleRateHz)
            , mNChannels(util::countChannels(cfg.channelMask))
            , mStartNs(systemTime(SYSTEM_TIME_MONOTONIC))
            , mGenerator(std::move(generator)) {}

    Result getCapturePosition(uint64_t &frames, uint64_t &time) const override {
        const nsecs_t deltaNs = getNowDeltaNs();
        frames = getNowFrames(deltaNs);
        time = uint64_t(deltaNs);
        return Result::OK;
    }

    nsecs_t getNowDeltaNs() const {
        return systemTime(SYSTEM_TIME_MONOTONIC) - mStartNs;
    }

    uint64_t getNowFrames(const nsecs_t deltaNs) const {
        return uint64_t(mSampleRateHz) * ns2us(deltaNs) / 1000000;
    }

    int read(void *data, size_t toReadBytes) override {
        int16_t *s = static_cast<int16_t *>(data);
        const unsigned nChannels = mNChannels;
        const unsigned requestedFrames = toReadBytes / nChannels / sizeof(*s);
        const unsigned availableFrames = getNowFrames(getNowDeltaNs()) - mSentFrames;
        const unsigned nFrames = std::min(requestedFrames, availableFrames);
        mSentFrames += nFrames;

        switch (nChannels) {
        case 1:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                *s = v; ++s;
            }
            break;

        case 2:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                s[0] = v;
                s[1] = v;
                s += 2;
            }
            break;

        case 3:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                s[0] = v;
                s[1] = v;
                s[2] = v;
                s += 3;
            }
            break;

        case 4:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                s[0] = v;
                s[1] = v;
                s[2] = v;
                s[3] = v;
                s += 4;
            }
            break;

        case 5:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                s[0] = v;
                s[1] = v;
                s[2] = v;
                s[3] = v;
                s[4] = v;
                s += 5;
            }
            break;

        default:
            for (unsigned f = nFrames; f > 0; --f) {
                const int16_t v = mGenerator();
                for (unsigned c = nChannels; c > 0; --c) { *s = v; ++s; }
            }
            break;
        }

        return nFrames * nChannels * sizeof(*s);
    }

    const unsigned mSampleRateHz;
    const unsigned mNChannels;
    const nsecs_t mStartNs;
    uint64_t mSentFrames = 0;
    G mGenerator;
};

// https://en.wikipedia.org/wiki/Busy_signal
struct BusySignalGenerator {
    BusySignalGenerator(const uint32_t sampleRateHz) : mSampleRateHz(sampleRateHz) {
        // 24/480 = 31/620, mValues must contain 50ms of audio samples
        const unsigned sz = sampleRateHz / 20;
        mValues.resize(sz);
        for (unsigned i = 0; i < sz; ++i) {
            const double a = double(i) * M_PI * 2 / sampleRateHz;
            mValues[i] = int16_t(10000.0 * (sin(480 * a) + sin(620 * a)));
        }
    }

    int16_t operator()() {
        const unsigned rate = mSampleRateHz;
        const unsigned p = mPhase;
        mPhase = (p + 1) % rate;
        return (p < rate / 2) * mValues[p % mValues.size()];
    }

    const unsigned mSampleRateHz;
    unsigned mPhase = 0;
    std::vector<int16_t> mValues;
};

struct RepeatGenerator {
    RepeatGenerator(std::vector<int16_t> v) : mValues(std::move(v)) {}

    int16_t operator()() {
        const unsigned p = mPhase;
        mPhase = (p + 1) % mValues.size();
        return mValues[p];
    }

    unsigned mPhase = 0;
    std::vector<int16_t> mValues;
};

std::vector<int16_t> generateSinePattern(uint32_t sampleRateHz,
                                         double freq,
                                         double amp) {
    std::vector<int16_t> result(3 * sampleRateHz / freq + .5);
    amp *= 32000.0;

    for (unsigned i = 0; i < result.size(); ++i) {
        const double a = double(i) * M_PI * 2 / sampleRateHz;
        result[i] = int16_t(amp * sin(a * freq));
    }

    return result;
}

template <class G> std::unique_ptr<GeneratedSource<G>>
createGeneratedSource(const AudioConfig &cfg, G generator) {
    return std::make_unique<GeneratedSource<G>>(cfg, std::move(generator));
}

}  // namespace

std::unique_ptr<DevicePortSource>
DevicePortSource::create(const DeviceAddress &address,
                         const AudioConfig &cfg,
                         const hidl_bitfield<AudioOutputFlag> &flags) {
    (void)flags;

    switch (address.device) {
    case AudioDevice::IN_BUILTIN_MIC:
        return TinyalsaSource::create(talsa::kPcmCard, talsa::kPcmDevice, cfg);

    case AudioDevice::IN_TELEPHONY_RX:
        return createGeneratedSource(cfg, BusySignalGenerator(cfg.sampleRateHz));

    case AudioDevice::IN_FM_TUNER:
        return createGeneratedSource(
            cfg, RepeatGenerator(generateSinePattern(cfg.sampleRateHz, 440.0, 1.0)));

    default:
        return nullptr;
    }
}

}  // namespace implementation
}  // namespace V6_0
}  // namespace audio
}  // namespace hardware
}  // namespace android
