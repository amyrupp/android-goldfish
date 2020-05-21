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

#include "input_stream.h"
#include "not_null.h"
#include "deleters.h"

AudioInputStream::AudioInputStream(audio_io_handle_t handle,
                                   audio_devices_t devices,
                                   const audio_config_t &cfg,
                                   audio_input_flags_t flags,
                                   std::string bus_address,
                                   audio_source_t source)
        : m_handle(handle)
        , m_devices(devices)
        , m_audio_config(cfg)
        , m_flags(flags)
        , m_bus_address(std::move(bus_address))
        , m_source(source) {
    memset(&m_stream, 0, sizeof(m_stream));
    memset(&m_pcm_config, 0, sizeof(m_pcm_config));

    m_stream.common.get_sample_rate = &s_get_sample_rate;
    m_stream.common.set_sample_rate = &s_set_sample_rate;
    m_stream.common.get_buffer_size = &s_get_buffer_size;
    m_stream.common.get_channels = &s_get_channels;
    m_stream.common.get_format = &s_get_format;
    m_stream.common.set_format = &s_set_format;
    m_stream.common.standby = &s_standby;
    m_stream.common.dump = &s_dump;
    m_stream.common.get_device = &s_get_device;
    m_stream.common.set_device = &s_set_device;
    m_stream.common.set_parameters = &s_set_parameters;
    m_stream.common.get_parameters = &s_get_parameters;
    m_stream.common.add_audio_effect = &s_add_audio_effect;
    m_stream.common.remove_audio_effect = &s_remove_audio_effect;
    m_stream.set_gain = &s_set_gain;
    m_stream.read = &s_read;
    m_stream.get_input_frames_lost = &s_get_input_frames_lost;
    m_stream.get_capture_position = &s_get_capture_position;
    m_stream.start = &s_start;
    m_stream.stop = &s_stop;
    m_stream.create_mmap_buffer = &s_create_mmap_buffer;
    m_stream.get_mmap_position = &s_get_mmap_position;
    m_stream.get_active_microphones = &s_get_active_microphones;
    m_stream.set_microphone_direction = &s_set_microphone_direction;
    m_stream.set_microphone_field_dimension = &s_set_microphone_field_dimension;
    m_stream.update_sink_metadata = &s_update_sink_metadata;
}

audio_stream_in_t &AudioInputStream::to_audio_stream_in() {
    return m_stream;
};

AudioInputStream &AudioInputStream::from(audio_stream_t &stream) {
    LOG_ALWAYS_FATAL_IF(stream.dump != &s_dump);
    return reinterpret_cast<AudioInputStream &>(stream);
}

const AudioInputStream &AudioInputStream::from(const audio_stream_t &stream) {
    return from(const_cast<audio_stream_t &>(stream));
}

AudioInputStream &AudioInputStream::from(audio_stream_in_t &stream) {
    return from(stream.common);
}

const AudioInputStream &AudioInputStream::from(const audio_stream_in_t &stream) {
    return from(stream.common);
}

uint32_t AudioInputStream::get_sample_rate() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_mutex);
    return m_audio_config.sample_rate;
}

int AudioInputStream::set_sample_rate(uint32_t rate) {
    ALOGE("rkir555 AudioInputStream::%s:%d rate=%u", __func__, __LINE__, rate);

    return -ENOSYS;
}

size_t AudioInputStream::get_buffer_size() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return 0;
}

audio_channel_mask_t AudioInputStream::get_channels() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_mutex);
    return m_audio_config.channel_mask;
}

audio_format_t AudioInputStream::get_format() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_mutex);
    return m_audio_config.format;
}

int AudioInputStream::set_format(audio_format_t format) {
    ALOGE("rkir555 AudioInputStream::%s:%d format=%d", __func__, __LINE__, format);

    return -ENOSYS;
}

int AudioInputStream::standby() {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::dump(int fd) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_mutex);
    dprintf(fd, "todo\n");
    return 0;
}

audio_devices_t AudioInputStream::get_device() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return 0;
}

int AudioInputStream::set_device(audio_devices_t device) {
    ALOGE("rkir555 AudioInputStream::%s:%d device=%u", __func__, __LINE__, device);

    return -EINVAL;
}

int AudioInputStream::set_parameters(const char *kv_pairs) {
    ALOGE("rkir555 AudioInputStream::%s:%d kvpairs=%s", __func__, __LINE__, kv_pairs);

    return -ENOSYS;
}

char *AudioInputStream::get_parameters(const char *keys) const {
    ALOGE("rkir555 AudioInputStream::%s:%d keys=%s", __func__, __LINE__, keys);

    return strdup("");
}

int AudioInputStream::add_audio_effect(effect_handle_t effect) {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::remove_audio_effect(effect_handle_t effect) {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::set_gain(float gain) {
    ALOGE("rkir555 AudioInputStream::%s:%d gain=%f", __func__, __LINE__, gain);

    return -ENOSYS;
}

ssize_t AudioInputStream::read(void *buffer, size_t bytes) {
    ALOGE("rkir555 AudioInputStream::%s:%d bytes=%zu", __func__, __LINE__, bytes);

    return 0;
}

uint32_t AudioInputStream::get_input_frames_lost() {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return 0;
}

int AudioInputStream::get_capture_position(int64_t &frames, int64_t &time) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::start() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::stop() const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::create_mmap_buffer(int32_t min_size_frames, struct audio_mmap_buffer_info &info) const {
    ALOGE("rkir555 AudioInputStream::%s:%d min_size_frames=%d", __func__, __LINE__, min_size_frames);

    return -ENOSYS;
}

int AudioInputStream::get_mmap_position(struct audio_mmap_position &pos) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::get_active_microphones(struct audio_microphone_characteristic_t *mic_array, size_t &mic_count) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::set_microphone_direction(audio_microphone_direction_t direction) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

int AudioInputStream::set_microphone_field_dimension(float zoom) const {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);

    return -ENOSYS;
}

void AudioInputStream::update_sink_metadata(const struct sink_metadata &metadata) {
    ALOGE("rkir555 AudioInputStream::%s:%d", __func__, __LINE__);
}

////////////////////////////////////////////////////////////////////////////////
uint32_t AudioInputStream::s_get_sample_rate(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_sample_rate();
}

int AudioInputStream::s_set_sample_rate(audio_stream_t *stream, uint32_t rate) {
    return from(DEREF(stream)).set_sample_rate(rate);
}

size_t AudioInputStream::s_get_buffer_size(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_buffer_size();
}

audio_channel_mask_t AudioInputStream::s_get_channels(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_channels();
}

audio_format_t AudioInputStream::s_get_format(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_format();
}

int AudioInputStream::s_set_format(audio_stream_t *stream, audio_format_t format) {
    return from(DEREF(stream)).set_format(format);
}

int AudioInputStream::s_standby(audio_stream_t *stream) {
    return from(DEREF(stream)).standby();
}

int AudioInputStream::s_dump(const audio_stream_t *stream, int fd) {
    return from(DEREF(stream)).dump(fd);
}

audio_devices_t AudioInputStream::s_get_device(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_device();
}

int AudioInputStream::s_set_device(audio_stream_t *stream, audio_devices_t device) {
    return from(DEREF(stream)).set_device(device);
}

int AudioInputStream::s_set_parameters(audio_stream_t *stream, const char *kvpairs) {
    return from(DEREF(stream)).set_parameters(kvpairs);
}

char *AudioInputStream::s_get_parameters(const audio_stream_t *stream, const char *keys) {
    return from(DEREF(stream)).get_parameters(keys);
}

int AudioInputStream::s_add_audio_effect(const audio_stream_t *stream, effect_handle_t effect) {
    return const_cast<AudioInputStream &>(from(DEREF(stream))).add_audio_effect(effect);
}

int AudioInputStream::s_remove_audio_effect(const audio_stream_t *stream, effect_handle_t effect) {
    return const_cast<AudioInputStream &>(from(DEREF(stream))).remove_audio_effect(effect);
}

int AudioInputStream::s_set_gain(audio_stream_in_t *stream, float gain) {
    return from(DEREF(stream)).set_gain(gain);
}

ssize_t AudioInputStream::s_read(audio_stream_in_t *stream, void *buffer, size_t bytes) {
    return from(DEREF(stream)).read(NOT_NULL(buffer), bytes);
}

uint32_t AudioInputStream::s_get_input_frames_lost(audio_stream_in_t *stream) {
    return from(DEREF(stream)).get_input_frames_lost();
}

int AudioInputStream::s_get_capture_position(const audio_stream_in_t *stream, int64_t *frames, int64_t *time) {
    return from(DEREF(stream)).get_capture_position(DEREF(frames), DEREF(time));
}

int AudioInputStream::s_start(const audio_stream_in_t *stream) {
    return from(DEREF(stream)).start();
}

int AudioInputStream::s_stop(const audio_stream_in_t *stream) {
    return from(DEREF(stream)).stop();
}

int AudioInputStream::s_create_mmap_buffer(const audio_stream_in_t *stream, int32_t min_size_frames, struct audio_mmap_buffer_info *info) {
    return from(DEREF(stream)).create_mmap_buffer(min_size_frames, DEREF(info));
}

int AudioInputStream::s_get_mmap_position(const audio_stream_in_t *stream, struct audio_mmap_position *pos) {
    return from(DEREF(stream)).get_mmap_position(DEREF(pos));
}

int AudioInputStream::s_get_active_microphones(const audio_stream_in_t *stream, struct audio_microphone_characteristic_t *mic_array, size_t *mic_count) {
    return from(DEREF(stream)).get_active_microphones(NOT_NULL(mic_array), DEREF(mic_count));
}

int AudioInputStream::s_set_microphone_direction(const audio_stream_in_t *stream, audio_microphone_direction_t direction) {
    return from(DEREF(stream)).set_microphone_direction(direction);
}

int AudioInputStream::s_set_microphone_field_dimension(const audio_stream_in_t *stream, float zoom) {
    return from(DEREF(stream)).set_microphone_field_dimension(zoom);
}

void AudioInputStream::s_update_sink_metadata(audio_stream_in_t *stream, const struct sink_metadata *metadata) {
    return from(DEREF(stream)).update_sink_metadata(DEREF(metadata));
}
