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

class AudioInputStream {
public:
    AudioInputStream(audio_io_handle_t handle,
                     audio_devices_t devices,
                     const audio_config_t &cfg,
                     audio_input_flags_t flags,
                     std::string bus_address,
                     audio_source_t source);

    audio_stream_in_t &to_audio_stream_in();
    static AudioInputStream &from(audio_stream_t &);
    static const AudioInputStream &from(const audio_stream_t &);
    static AudioInputStream &from(audio_stream_in_t &);
    static const AudioInputStream &from(const audio_stream_in_t &);

private:
    audio_stream_in_t m_stream;
    const audio_io_handle_t m_handle;
    const audio_devices_t m_devices;
    const audio_config_t m_audio_config;
    const audio_input_flags_t m_flags;
    const std::string m_bus_address;
    const audio_source_t m_source;
    struct pcm_config m_pcm_config;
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
    int set_gain(float gain);
    ssize_t read(void *buffer, size_t bytes);
    uint32_t get_input_frames_lost();
    int get_capture_position(int64_t &frames, int64_t &time) const;
    int start() const;
    int stop() const;
    int create_mmap_buffer(int32_t min_size_frames, struct audio_mmap_buffer_info &info) const;
    int get_mmap_position(struct audio_mmap_position &pos) const;
    int get_active_microphones(struct audio_microphone_characteristic_t *mic_array, size_t &mic_count) const;
    int set_microphone_direction(audio_microphone_direction_t direction) const;
    int set_microphone_field_dimension(float zoom) const;
    void update_sink_metadata(const struct sink_metadata &metadata);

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
    static int s_set_gain(audio_stream_in_t *, float);
    static ssize_t s_read(audio_stream_in_t *, void *, size_t);
    static uint32_t s_get_input_frames_lost(audio_stream_in_t *);
    static int s_get_capture_position(const audio_stream_in_t *, int64_t *, int64_t *);
    static int s_start(const audio_stream_in_t *);
    static int s_stop(const audio_stream_in_t *);
    static int s_create_mmap_buffer(const audio_stream_in_t *, int32_t, struct audio_mmap_buffer_info *);
    static int s_get_mmap_position(const audio_stream_in_t *, struct audio_mmap_position *);
    static int s_get_active_microphones(const audio_stream_in_t *, struct audio_microphone_characteristic_t *, size_t *);
    static int s_set_microphone_direction(const audio_stream_in_t *, audio_microphone_direction_t direction);
    static int s_set_microphone_field_dimension(const audio_stream_in_t *, float);
    static void s_update_sink_metadata(audio_stream_in_t *, const struct sink_metadata *);
};
