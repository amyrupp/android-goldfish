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
#include "stream_impl.h"
#include "util.h"

namespace android {
namespace hardware {
namespace audio {
namespace V6_0 {
namespace implementation {

using ::android::hardware::Void;

StreamBase::StreamBase(int32_t ioHandle,
                     const DeviceAddress& device,
                     const AudioConfig& config,
                     hidl_bitfield<AudioInputFlag> flags)
        : m_ioHandle(ioHandle)
        , m_device(device)
        , m_config(config)
        , m_flags(flags)
{}

uint64_t StreamBase::getFrameSize() const {
    return util::countChannels(m_config.channelMask)
        * util::getBytesPerSample(m_config.format);
}

uint64_t StreamBase::getFrameCount() const {
    return m_config.frameCount;
}

uint64_t StreamBase::getBufferSize() const {
    return getFrameSize() * getFrameCount();
}

uint32_t StreamBase::getSampleRate() const {
    return m_config.sampleRateHz;
}

void StreamBase::getSupportedSampleRates(AudioFormat format,
                                         IStream::getSupportedSampleRates_cb _hidl_cb) const {
    if (std::find(util::kSupportedAudioFormats.begin(),
                  util::kSupportedAudioFormats.end(),
                  format) == util::kSupportedAudioFormats.end()) {
        _hidl_cb(Result::OK, {});
    } else {
        _hidl_cb(Result::OK, {util::kSupportedRatesHz.begin(),
                  util::kSupportedRatesHz.end()});
    }
}

Result StreamBase::setSampleRate(uint32_t sampleRateHz) const {
    (void)sampleRateHz;
    return Result::NOT_SUPPORTED;
}

hidl_bitfield<AudioChannelMask> StreamBase::getChannelMask() const {
    return m_config.channelMask;
}

Result StreamBase::setChannelMask(hidl_bitfield<AudioChannelMask> mask) const {
    return Result::NOT_SUPPORTED;
}

AudioFormat StreamBase::getFormat() const {
    return m_config.format;
}

void StreamBase::getSupportedFormats(IStream::getSupportedFormats_cb _hidl_cb) const {
    _hidl_cb(Result::OK,
             {util::kSupportedAudioFormats.begin(),
              util::kSupportedAudioFormats.end()});
}

Result StreamBase::setFormat(AudioFormat format) const {
    return Result::NOT_SUPPORTED;
}

void StreamBase::getAudioProperties(IStream::getAudioProperties_cb _hidl_cb) const {
    _hidl_cb(m_config.sampleRateHz, m_config.channelMask, m_config.format);
}

void StreamBase::getDevices(IStream::getDevices_cb _hidl_cb) const {
    _hidl_cb(Result::OK, {m_device});
}

Result StreamBase::setDevices(const hidl_vec<DeviceAddress>& devices) const {
    (void)devices;
    return Result::NOT_SUPPORTED;
}

}  // namespace implementation
}  // namespace V6_0
}  // namespace audio
}  // namespace hardware
}  // namespace android
