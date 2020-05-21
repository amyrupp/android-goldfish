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

#include <memory>
#include <log/log.h>
#include "device.h"
#include "input_stream.h"
#include "output_stream.h"
#include "util.h"
#include "not_null.h"

constexpr unsigned int kPcmCard = 0;
constexpr int kPcmDevice = 0;
constexpr size_t kInPersiodMs = 15;
constexpr size_t kInPersiodCount = 4;
constexpr size_t kOutPersiodMs = 15;
constexpr size_t kOutPersiodCount = 4;

namespace {
const char *empty_string_if_null(const char* s) {
    return s ? s : "";
}
}  // namespace

std::mutex g_gadev_mutex;
std::unique_ptr<AudioDevice> g_gadev;   // inputs and outputs are global
int g_gadev_refcounter = 0;

int AudioDevice::open(const hw_module_t *mod, hw_device_t *&device) {
    std::unique_lock<std::mutex> lock(g_gadev_mutex);

    if (!g_gadev) {
        LOG_ALWAYS_FATAL_IF(g_gadev_refcounter != 0);
        g_gadev = std::make_unique<AudioDevice>(mod);
    }

    device = &(g_gadev.get()->m_device.common);
    ++g_gadev_refcounter;
    return 0;
}

int AudioDevice::s_close(hw_device_t *dev) {
    AudioDevice &gadev = from(DEREF(dev));

    std::unique_lock<std::mutex> lock(g_gadev_mutex);
    LOG_ALWAYS_FATAL_IF(&gadev != g_gadev.get());
    if (--g_gadev_refcounter == 0) {
        g_gadev.reset();
    }
    return 0;
}

AudioDevice::AudioDevice(const hw_module_t *mod) {
    memset(&m_device, 0, sizeof(m_device));

    m_device.common.tag = HARDWARE_DEVICE_TAG;
    m_device.common.version = AUDIO_DEVICE_API_VERSION_3_0;
    m_device.common.module = const_cast<struct hw_module_t *>(mod);
    m_device.common.close = &s_close;

    m_device.get_supported_devices = &s_get_supported_devices;
    m_device.init_check = &s_init_check;
    m_device.set_voice_volume = &s_set_voice_volume;
    m_device.set_master_volume = &s_set_master_volume;
    m_device.get_master_volume = &s_get_master_volume;
    m_device.set_mode = &s_set_mode;
    m_device.set_mic_mute = &s_set_mic_mute;
    m_device.get_mic_mute = &s_get_mic_mute;
    m_device.set_parameters = &s_set_parameters;
    m_device.get_parameters = &s_get_parameters;
    m_device.get_input_buffer_size = &s_get_input_buffer_size;
    m_device.open_output_stream = &s_open_output_stream;
    m_device.close_output_stream = &s_close_output_stream;
    m_device.open_input_stream = &s_open_input_stream;
    m_device.close_input_stream = &s_close_input_stream;
    m_device.get_microphones = s_get_microphones;
    m_device.dump = &s_dump;
    m_device.set_master_mute = &s_set_master_mute;
    m_device.get_master_mute = &s_get_master_mute;
    m_device.create_audio_patch = &s_create_audio_patch;
    m_device.release_audio_patch = &s_release_audio_patch;
    m_device.get_audio_port = &s_get_audio_port;
    m_device.set_audio_port_config = &s_set_audio_port_config;

    m_mixer = std::move(Mixer::open(kPcmCard));
}

AudioDevice::~AudioDevice() {

}

AudioDevice &AudioDevice::from(hw_device_t &dev) {
    LOG_ALWAYS_FATAL_IF(dev.close != &s_close);
    return reinterpret_cast<AudioDevice &>(dev);
}

const AudioDevice &AudioDevice::from(const hw_device_t &dev) {
    return from(const_cast<hw_device_t &>(dev));
}

AudioDevice &AudioDevice::from(audio_hw_device &adev) {
    return from(adev.common);
}

const AudioDevice &AudioDevice::from(const audio_hw_device &adev) {
    return from(const_cast<audio_hw_device &>(adev));
}

uint32_t AudioDevice::get_supported_devices() const {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);
    return -ENOSYS; // deprecated
}

int AudioDevice::init_check() const {
    return 0;           // no-op
}

int AudioDevice::set_voice_volume(float volume) {
    return 0;           // no-op
}

int AudioDevice::set_master_volume(float volume) {
    return -ENOSYS;     // N/A
}

int AudioDevice::get_master_volume(float &volume) const {
    return -ENOSYS;     // N/A
}

int AudioDevice::set_mode(audio_mode_t mode) {
    return 0;           // no-op
}

int AudioDevice::set_mic_mute(bool muted) {
    ALOGE("rkir555 AudioDevice::%s:%d muted=%d", __func__, __LINE__, muted);

    std::unique_lock<std::mutex> lock(m_mutex);
    m_mic_muted = muted;
    return 0;
}

int AudioDevice::get_mic_mute(bool &muted) const {
    ALOGE("rkir555 AudioDevice::%s:%d muted=%d", __func__, __LINE__, muted);

    std::unique_lock<std::mutex> lock(m_mutex);
    muted = m_mic_muted;
    return 0;
}

int AudioDevice::set_parameters(const char *kv_pairs) {
    ALOGE("rkir555 AudioDevice::%s:%d kv_pairs='%s'", __func__, __LINE__, kv_pairs);
    return 0;           // no-op
}

char* AudioDevice::get_parameters(const char *keys) const {
    ALOGE("rkir555 AudioDevice::%s:%d keys='%s'", __func__, __LINE__, keys);
    return strdup("");  // no-op
}

size_t AudioDevice::get_input_buffer_size(const audio_config_t &cfg) const {
    return get_buffer_size(kInPersiodMs, cfg.sample_rate, cfg.format, cfg.channel_mask);
}

int AudioDevice::open_output_stream(audio_io_handle_t handle,
                                    audio_devices_t devices,
                                    audio_output_flags_t flags,
                                    const audio_config_t &cfg,
                                    audio_stream_out_t *&stream,
                                    std::string bus_address) {
    int ret = check_audio_config(cfg);
    if (ret) {
        return ret;
    }

    auto ga_ostream = std::make_unique<AudioOutputStream>(
        handle, devices, flags, cfg, std::move(bus_address));

    std::unique_lock<std::mutex> lock(m_mutex);
    if (!ga_ostream->bus_address().empty()) {
        const auto r = m_output_streams.insert({ga_ostream->bus_address(),
                                                ga_ostream.get()});
        if (!r.second) {
            return -EINVAL;
        }
    }

    stream = &(ga_ostream.release()->to_audio_stream_out());
    return 0;
}

void AudioDevice::close_output_stream(audio_stream_out_t &raw_ostream) {
    std::unique_ptr<AudioOutputStream> ostream(&AudioOutputStream::from(raw_ostream));

    std::unique_lock<std::mutex> lock(m_mutex);
    if (!ostream->bus_address().empty()) {
        LOG_ALWAYS_FATAL_IF(m_output_streams.erase(ostream->bus_address()) == 0);
    }
}

int AudioDevice::open_input_stream(audio_io_handle_t handle,
                                   audio_devices_t devices,
                                   const audio_config_t &cfg,
                                   audio_stream_in_t *&stream,
                                   audio_input_flags_t flags,
                                   std::string bus_address,
                                   audio_source_t source) {
    int ret = check_audio_config(cfg);
    if (ret) {
        return ret;
    }

    auto ga_istream = std::make_unique<AudioInputStream>(
        handle, devices, cfg, flags, std::move(bus_address), source);
    stream = &(ga_istream.release()->to_audio_stream_in());
    return 0;
}

void AudioDevice::close_input_stream(audio_stream_in_t &raw_istream) {
    std::unique_ptr<AudioInputStream> istream(&AudioInputStream::from(raw_istream));
}

int AudioDevice::get_microphones(struct audio_microphone_characteristic_t *mic_array,
                                 size_t &mic_count) const {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    mic_count = 0;
    return 0;
}

int AudioDevice::dump(int fd) const {
    dprintf(fd, "todo\n");

    return 0;
}

int AudioDevice::set_master_mute(bool muted) {
    std::unique_lock<std::mutex> lock(m_mutex);
    m_master_muted = muted;
    return 0;
}

int AudioDevice::get_master_mute(bool &muted) const {
    std::unique_lock<std::mutex> lock(m_mutex);
    muted = m_master_muted;
    return 0;
}

int AudioDevice::create_audio_patch(unsigned int num_sources,
                                    const struct audio_port_config *sources,
                                    unsigned int num_sinks,
                                    const struct audio_port_config *sinks,
                                    audio_patch_handle_t &handle) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_mutex);
    // TODO

    ++m_last_patch_handle;
    handle = m_last_patch_handle;
    return 0;
}

int AudioDevice::release_audio_patch(audio_patch_handle_t handle) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    return 0;
}

int AudioDevice::get_audio_port(struct audio_port &port) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioDevice::set_audio_port_config(const struct audio_port_config &cfg) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    const std::string bus_address(NOT_NULL(cfg.ext.device.address));

    std::unique_lock<std::mutex> lock(m_mutex);
    const auto i = m_output_streams.find(bus_address);
    return (i != m_output_streams.end()) ?
        DEREF(i->second).set_audio_port_config(cfg) : -EINVAL;
}

int AudioDevice::add_device_effect(audio_port_handle_t device, effect_handle_t effect) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioDevice::remove_device_effect(audio_port_handle_t device, effect_handle_t effect) {
    ALOGE("rkir555 AudioDevice::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

////////////////////////////////////////////////////////////////////////////////
uint32_t AudioDevice::s_get_supported_devices(const audio_hw_device_t *dev) {
    return from(DEREF(dev)).get_supported_devices();
}

int AudioDevice::s_init_check(const audio_hw_device_t *dev) {
    return from(DEREF(dev)).init_check();
}

int AudioDevice::s_set_voice_volume(audio_hw_device_t *dev, float volume) {
    return from(DEREF(dev)).set_voice_volume(volume);
}

int AudioDevice::s_set_master_volume(audio_hw_device_t *dev, float volume) {
    return from(DEREF(dev)).set_master_volume(volume);
}

int AudioDevice::s_get_master_volume(audio_hw_device_t *dev, float *volume) {
    return from(DEREF(dev)).get_master_volume(DEREF(volume));
}

int AudioDevice::s_set_mode(audio_hw_device_t *dev, audio_mode_t mode) {
    return from(DEREF(dev)).set_mode(mode);
}

int AudioDevice::s_set_mic_mute(audio_hw_device_t *dev, bool muted) {
    return from(DEREF(dev)).set_mic_mute(muted);
}

int AudioDevice::s_get_mic_mute(const audio_hw_device_t *dev, bool *muted) {
    return from(DEREF(dev)).get_mic_mute(DEREF(muted));
}

int AudioDevice::s_set_parameters(struct audio_hw_device *dev, const char *kv_pairs) {
    return from(DEREF(dev)).set_parameters(NOT_NULL(kv_pairs));
}

char *AudioDevice::s_get_parameters(const audio_hw_device_t *dev, const char *keys) {
    return from(DEREF(dev)).get_parameters(NOT_NULL(keys));
}

size_t AudioDevice::s_get_input_buffer_size(const audio_hw_device_t *dev,
                                            const struct audio_config *config) {
    return from(DEREF(dev)).get_input_buffer_size(DEREF(config));
}

int AudioDevice::s_open_output_stream(audio_hw_device_t *dev,
                                      audio_io_handle_t handle,
                                      audio_devices_t devices,
                                      audio_output_flags_t flags,
                                      struct audio_config *config,
                                      audio_stream_out_t **stream,
                                      const char *bus_address) {
    return from(DEREF(dev)).open_output_stream(
        handle,
        devices,
        flags,
        DEREF(config),
        DEREF(stream),
        empty_string_if_null(bus_address));
}

void AudioDevice::s_close_output_stream(audio_hw_device_t *dev,
                                        audio_stream_out_t *stream) {
    from(DEREF(dev)).close_output_stream(DEREF(stream));
}

int AudioDevice::s_open_input_stream(audio_hw_device_t *dev,
                                     audio_io_handle_t handle,
                                     audio_devices_t devices,
                                     audio_config_t *config,
                                     audio_stream_in_t **stream,
                                     audio_input_flags_t flags,
                                     const char *bus_address,
                                     audio_source_t source) {
    return from(DEREF(dev)).open_input_stream(
        handle,
        devices,
        DEREF(config),
        DEREF(stream),
        flags,
        empty_string_if_null(bus_address),
        source);
}

void AudioDevice::s_close_input_stream(audio_hw_device_t *dev,
                                       audio_stream_in_t *stream) {
    from(DEREF(dev)).close_input_stream(DEREF(stream));
}

int AudioDevice::s_get_microphones(const audio_hw_device_t *dev,
                                   struct audio_microphone_characteristic_t *mic_array,
                                   size_t *mic_count) {
    return from(DEREF(dev)).get_microphones(NOT_NULL(mic_array), DEREF(mic_count));
}

int AudioDevice::s_dump(const audio_hw_device_t *dev, int fd) {
    return from(DEREF(dev)).dump(fd);
}

int AudioDevice::s_set_master_mute(audio_hw_device_t *dev, bool muted) {
    return from(DEREF(dev)).set_master_mute(muted);
}

int AudioDevice::s_get_master_mute(audio_hw_device_t *dev, bool *muted) {
    return from(DEREF(dev)).get_master_mute(DEREF(muted));
}

int AudioDevice::s_create_audio_patch(audio_hw_device_t *dev,
                                      unsigned int num_sources,
                                      const struct audio_port_config *sources_cfg,
                                      unsigned int num_sinks,
                                      const struct audio_port_config *sinks_cfg,
                                      audio_patch_handle_t *handle) {
    return from(DEREF(dev)).create_audio_patch(
        num_sources, NOT_NULL(sources_cfg),
        num_sinks, NOT_NULL(sinks_cfg),
        DEREF(handle));
}

int AudioDevice::s_release_audio_patch(audio_hw_device_t *dev,
                                       audio_patch_handle_t handle) {
    return from(DEREF(dev)).release_audio_patch(handle);
}

int AudioDevice::s_get_audio_port(audio_hw_device_t *dev, struct audio_port *port) {
    return from(DEREF(dev)).get_audio_port(DEREF(port));
}

int AudioDevice::s_set_audio_port_config(audio_hw_device_t *dev,
                                         const struct audio_port_config *config) {
    return from(DEREF(dev)).set_audio_port_config(DEREF(config));
}

int AudioDevice::s_add_device_effect(audio_hw_device_t *dev,
                                     audio_port_handle_t device,
                                     effect_handle_t effect) {
    return from(DEREF(dev)).add_device_effect(device, effect);
}

int AudioDevice::s_remove_device_effect(audio_hw_device_t *dev,
                                        audio_port_handle_t device,
                                        effect_handle_t effect) {
    return from(DEREF(dev)).remove_device_effect(device, effect);
}
