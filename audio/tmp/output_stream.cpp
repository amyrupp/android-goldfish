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

#include "output_stream.h"
#include "not_null.h"
#include "deleters.h"

namespace {

int empty_stream_callback(stream_callback_event_t, void *, void *) { return 0; }

}  // namespace

AudioOutputStream::AudioOutputStream(audio_io_handle_t handle,
                                     audio_devices_t devices,
                                     audio_output_flags_t flags,
                                     const audio_config_t &cfg,
                                     std::string bus_address)
        : m_handle(handle)
        , m_devices(devices)
        , m_flags(flags)
        , m_audio_config(cfg)
        , m_bus_address(std::move(bus_address))
        , m_callback(&empty_stream_callback) {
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
    m_stream.get_latency = &s_get_latency;
    m_stream.set_volume = &s_set_volume;
    m_stream.write = &s_write;
    m_stream.get_render_position = &s_get_render_position;
    m_stream.get_next_write_timestamp = &s_get_next_write_timestamp;
    m_stream.set_callback = &s_set_callback;
    m_stream.pause = &s_pause;
    m_stream.resume = &s_resume;
    m_stream.drain = &s_drain;
    m_stream.flush = &s_flush;
    m_stream.get_presentation_position = &s_get_presentation_position;
    m_stream.start = &s_start;
    m_stream.stop = &s_stop;
    m_stream.create_mmap_buffer = &s_create_mmap_buffer;
    m_stream.get_mmap_position = &s_get_mmap_position;
    m_stream.update_source_metadata = &s_update_source_metadata;
}

audio_stream_out_t &AudioOutputStream::to_audio_stream_out() {
    return m_stream;
};

AudioOutputStream &AudioOutputStream::from(audio_stream_t &stream) {
    LOG_ALWAYS_FATAL_IF(stream.dump != &s_dump);
    return reinterpret_cast<AudioOutputStream &>(stream);
};

const AudioOutputStream &AudioOutputStream::from(const audio_stream_t &stream) {
    return from(const_cast<audio_stream_t &>(stream));
}

AudioOutputStream &AudioOutputStream::from(audio_stream_out_t &stream) {
    return from(stream.common);
};

const AudioOutputStream &AudioOutputStream::from(const audio_stream_out_t &stream) {
    return from(stream.common);
}

const std::string &AudioOutputStream::bus_address() const {
    return m_bus_address;
}

int AudioOutputStream::set_audio_port_config(const struct audio_port_config &cfg) {
    return -ENOSYS;
}

uint32_t AudioOutputStream::get_sample_rate() const {
    return m_audio_config.sample_rate;
}

int AudioOutputStream::set_sample_rate(uint32_t rate) {
    return -ENOSYS;
}

size_t AudioOutputStream::get_buffer_size() const {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_pcm_config.period_size * audio_stream_out_frame_size(&m_stream);
}

audio_channel_mask_t AudioOutputStream::get_channels() const {
    return m_audio_config.channel_mask;
}

audio_format_t AudioOutputStream::get_format() const {
    return m_audio_config.format;
}

int AudioOutputStream::set_format(audio_format_t format) {
    return -ENOSYS;
}

int AudioOutputStream::standby() {
    return -ENOSYS;
}

int AudioOutputStream::dump(int fd) const {
    std::unique_lock<std::mutex> lock(m_mutex);
    dprintf(fd, "todo\n");
    return 0;
}

audio_devices_t AudioOutputStream::get_device() const {
    return m_devices;
}

int AudioOutputStream::set_device(audio_devices_t device) {
    return -EINVAL;
}

int AudioOutputStream::set_parameters(const char *kvpairs) {
    return -ENOSYS;
}

char *AudioOutputStream::get_parameters(const char *keys) const {
    return strdup("");
}

int AudioOutputStream::add_audio_effect(effect_handle_t effect) {
    return -ENOSYS;
}

int AudioOutputStream::remove_audio_effect(effect_handle_t effect) {
    return -ENOSYS;
}

uint32_t AudioOutputStream::get_latency() const {
    return 0;
}

int AudioOutputStream::set_volume(float left, float right) {
    return -ENOSYS;
}

ssize_t AudioOutputStream::write(const void *buffer, size_t size) {
    return 0;
}

int AudioOutputStream::get_render_position(uint32_t &frames) const {
    return -ENOSYS;
}

int AudioOutputStream::get_next_write_timestamp(int64_t &tm) const {
    return -ENOSYS;
}

int AudioOutputStream::set_callback(stream_callback_t callback, void *cookie) {
    return -ENOSYS;
}

int AudioOutputStream::pause() {
    return -ENOSYS;
}

int AudioOutputStream::resume() {
    return -ENOSYS;
}

int AudioOutputStream::drain(audio_drain_type_t type) {
    return -ENOSYS;
}

int AudioOutputStream::flush() {
    return -ENOSYS;
}

int AudioOutputStream::get_presentation_position(uint64_t &frames, struct timespec &tm) const {
    return -ENOSYS;
}

int AudioOutputStream::start() const {
    return -ENOSYS;
}

int AudioOutputStream::stop() const {
    return -ENOSYS;
}

int AudioOutputStream::create_mmap_buffer(int32_t min_size_frames, struct audio_mmap_buffer_info &info) const {
    return -ENOSYS;
}

int AudioOutputStream::get_mmap_position(struct audio_mmap_position &pos) const {
    return -ENOSYS;
}

void AudioOutputStream::update_source_metadata(const struct source_metadata &source_metadata) {
}

////////////////////////////////////////////////////////////////////////////////

uint32_t AudioOutputStream::s_get_sample_rate(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_sample_rate();
}

int AudioOutputStream::s_set_sample_rate(audio_stream_t *stream, uint32_t rate) {
    return from(DEREF(stream)).set_sample_rate(rate);
}

size_t AudioOutputStream::s_get_buffer_size(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_buffer_size();
}

audio_channel_mask_t AudioOutputStream::s_get_channels(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_channels();
}

audio_format_t AudioOutputStream::s_get_format(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_format();
}

int AudioOutputStream::s_set_format(audio_stream_t *stream, audio_format_t format) {
    return from(DEREF(stream)).set_format(format);
}

int AudioOutputStream::s_standby(audio_stream_t *stream) {
    return from(DEREF(stream)).standby();
}

int AudioOutputStream::s_dump(const audio_stream_t *stream, int fd) {
    return from(DEREF(stream)).dump(fd);
}

audio_devices_t AudioOutputStream::s_get_device(const audio_stream_t *stream) {
    return from(DEREF(stream)).get_device();
}

int AudioOutputStream::s_set_device(audio_stream_t *stream, audio_devices_t device) {
    return from(DEREF(stream)).set_device(device);
}

int AudioOutputStream::s_set_parameters(audio_stream_t *stream, const char *kvpairs) {
    return from(DEREF(stream)).set_parameters(kvpairs);
}

char *AudioOutputStream::s_get_parameters(const audio_stream_t *stream, const char *keys) {
    return from(DEREF(stream)).get_parameters(keys);
}

int AudioOutputStream::s_add_audio_effect(const audio_stream_t *stream, effect_handle_t effect) {
    return const_cast<AudioOutputStream &>(from(DEREF(stream))).add_audio_effect(effect);
}

int AudioOutputStream::s_remove_audio_effect(const audio_stream_t *stream, effect_handle_t effect) {
    return const_cast<AudioOutputStream &>(from(DEREF(stream))).remove_audio_effect(effect);
}

uint32_t AudioOutputStream::s_get_latency(const audio_stream_out_t *stream) {
    return from(DEREF(stream)).get_latency();
}

int AudioOutputStream::s_set_volume(audio_stream_out_t *stream, float left, float right) {
    return from(DEREF(stream)).set_volume(left, right);
}

ssize_t AudioOutputStream::s_write(audio_stream_out_t *stream, const void *buffer, size_t size) {
    return from(DEREF(stream)).write(NOT_NULL(buffer), size);
}

int AudioOutputStream::s_get_render_position(const audio_stream_out_t *stream, uint32_t *frames) {
    return from(DEREF(stream)).get_render_position(DEREF(frames));
}

int AudioOutputStream::s_get_next_write_timestamp(const audio_stream_out_t *stream, int64_t *tm) {
    return from(DEREF(stream)).get_next_write_timestamp(DEREF(tm));
}

int AudioOutputStream::s_set_callback(audio_stream_out_t *stream, stream_callback_t callback, void *cookie) {
    return from(DEREF(stream)).set_callback(NOT_NULL(callback), cookie);
}

int AudioOutputStream::s_pause(audio_stream_out_t *stream) {
    return from(DEREF(stream)).pause();
}

int AudioOutputStream::s_resume(audio_stream_out_t *stream) {
    return from(DEREF(stream)).resume();
}

int AudioOutputStream::s_drain(audio_stream_out_t *stream, audio_drain_type_t type) {
    return from(DEREF(stream)).drain(type);
}

int AudioOutputStream::s_flush(audio_stream_out_t *stream) {
    return from(DEREF(stream)).flush();
}

int AudioOutputStream::s_get_presentation_position(const audio_stream_out_t *stream, uint64_t *frames, struct timespec *tm) {
    return from(DEREF(stream)).get_presentation_position(DEREF(frames), DEREF(tm));
}

int AudioOutputStream::s_start(const audio_stream_out_t *stream) {
    return const_cast<AudioOutputStream &>(from(DEREF(stream))).start();
}

int AudioOutputStream::s_stop(const audio_stream_out_t *stream) {
    return const_cast<AudioOutputStream &>(from(DEREF(stream))).start();
}

int AudioOutputStream::s_create_mmap_buffer(const audio_stream_out_t *stream, int32_t min_size_frames, struct audio_mmap_buffer_info *info) {
    return from(DEREF(stream)).create_mmap_buffer(min_size_frames, DEREF(info));
}

int AudioOutputStream::s_get_mmap_position(const audio_stream_out_t *stream, struct audio_mmap_position *pos) {
    return from(DEREF(stream)).get_mmap_position(DEREF(pos));
}

void AudioOutputStream::s_update_source_metadata(audio_stream_out_t *stream, const struct source_metadata *metadata) {
    return from(DEREF(stream)).update_source_metadata(DEREF(metadata));
}
