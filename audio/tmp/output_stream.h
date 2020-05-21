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

#pragma once
#include <mutex>
#include <string>
#include <hardware/audio.h>
#include <tinyalsa/asoundlib.h>

class AudioOutputStream {
public:
    AudioOutputStream(audio_io_handle_t handle,
                      audio_devices_t devices,
                      audio_output_flags_t flags,
                      const audio_config_t &cfg,
                      std::string bus_address);

    audio_stream_out_t &to_audio_stream_out();
    static AudioOutputStream &from(audio_stream_t &);
    static const AudioOutputStream &from(const audio_stream_t &);
    static AudioOutputStream &from(audio_stream_out_t &);
    static const AudioOutputStream &from(const audio_stream_out_t &);
    const std::string &bus_address() const;
    int set_audio_port_config(const struct audio_port_config &cfg);

private:
    audio_stream_out_t m_stream;
    const audio_io_handle_t m_handle;
    const audio_devices_t m_devices;
    const audio_output_flags_t m_flags;
    const audio_config_t m_audio_config;
    const std::string m_bus_address;
    struct pcm_config m_pcm_config;
    stream_callback_t m_callback;
    void *m_callback_cookie = nullptr;
    bool m_standby = true;
    mutable std::mutex m_mutex;

    uint32_t get_sample_rate() const;
    int set_sample_rate(uint32_t rate);
    size_t get_buffer_size() const;
    audio_channel_mask_t get_channels() const;
    audio_format_t get_format() const;
    int set_format(audio_format_t format);
    int standby();
    int dump(int fd) const;
    audio_devices_t get_device() const;
    int set_device(audio_devices_t device);
    int set_parameters(const char *kvpairs);
    char *get_parameters(const char *keys) const;
    int add_audio_effect(effect_handle_t effect);
    int remove_audio_effect(effect_handle_t effect);
    uint32_t get_latency() const;
    int set_volume(float, float);
    ssize_t write(const void *buffer, size_t size);
    int get_render_position(uint32_t &frames) const;
    int get_next_write_timestamp(int64_t &tm) const;
    int set_callback(stream_callback_t callback, void *cookie);
    int pause();
    int resume();
    int drain(audio_drain_type_t type);
    int flush();
    int get_presentation_position(uint64_t &frames, struct timespec &tm) const;
    int start() const;
    int stop() const;
    int create_mmap_buffer(int32_t min_size_frames, struct audio_mmap_buffer_info &info) const;
    int get_mmap_position(struct audio_mmap_position &pos) const;
    void update_source_metadata(const struct source_metadata &source_metadata);

    static uint32_t s_get_sample_rate(const audio_stream_t *);
    static int s_set_sample_rate(audio_stream_t *, uint32_t);
    static size_t s_get_buffer_size(const audio_stream_t *);
    static audio_channel_mask_t s_get_channels(const audio_stream_t *);
    static audio_format_t s_get_format(const audio_stream_t *);
    static int s_set_format(audio_stream_t *, audio_format_t);
    static int s_standby(audio_stream_t *);
    static int s_dump(const audio_stream_t *, int);
    static audio_devices_t s_get_device(const audio_stream_t *);
    static int s_set_device(audio_stream_t *, audio_devices_t);
    static int s_set_parameters(audio_stream_t *, const char *);
    static char *s_get_parameters(const audio_stream_t *, const char *);
    static int s_add_audio_effect(const audio_stream_t *, effect_handle_t);
    static int s_remove_audio_effect(const audio_stream_t *, effect_handle_t);
    static uint32_t s_get_latency(const audio_stream_out_t *);
    static int s_set_volume(audio_stream_out_t *, float, float);
    static ssize_t s_write(audio_stream_out_t *, const void *, size_t);
    static int s_get_render_position(const audio_stream_out_t *, uint32_t *);
    static int s_get_next_write_timestamp(const audio_stream_out_t *, int64_t *);
    static int s_set_callback(audio_stream_out_t *, stream_callback_t, void *);
    static int s_pause(audio_stream_out_t *);
    static int s_resume(audio_stream_out_t *);
    static int s_drain(audio_stream_out_t *, audio_drain_type_t);
    static int s_flush(audio_stream_out_t *);
    static int s_get_presentation_position(const audio_stream_out_t *, uint64_t *, struct timespec *);
    static int s_start(const audio_stream_out_t *);
    static int s_stop(const audio_stream_out_t *);
    static int s_create_mmap_buffer(const audio_stream_out_t *, int32_t, struct audio_mmap_buffer_info *);
    static int s_get_mmap_position(const audio_stream_out_t *, struct audio_mmap_position *);
    static void s_update_source_metadata(audio_stream_out_t *, const struct source_metadata*);
};
