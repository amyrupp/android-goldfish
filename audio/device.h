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
#include <string>
#include <unordered_map>
#include <mutex>
#include <hardware/hardware.h>
#include <hardware/audio.h>
#include "output_stream.h"
#include "mixer.h"

class AudioDevice {
public:
    ~AudioDevice();
    AudioDevice(const hw_module_t *mod);

    static int open(const hw_module_t *mod, hw_device_t *&device);

private:
    audio_hw_device_t m_device;
    Mixer::mixer_ptr m_mixer;
    std::unordered_map<std::string, AudioOutputStream*> m_output_streams;
    audio_patch_handle_t m_last_patch_handle = 0;
    bool m_master_muted = false;
    bool m_mic_muted = false;
    mutable std::mutex m_mutex;

    static AudioDevice &from(hw_device_t &);
    static const AudioDevice &from(const hw_device_t &);
    static AudioDevice &from(audio_hw_device &);
    static const AudioDevice &from(const audio_hw_device &);
    static int s_close(hw_device_t *dev);

    uint32_t get_supported_devices() const;
    int init_check() const;
    int set_voice_volume(float volume);
    int set_master_volume(float volume);
    int get_master_volume(float &volume) const;
    int set_mode(audio_mode_t mode);
    int set_mic_mute(bool muted);
    int get_mic_mute(bool &muted) const;
    int set_parameters(const char *kv_pairs);
    char* get_parameters(const char *keys) const;
    size_t get_input_buffer_size(const audio_config_t &cfg) const;
    int open_output_stream(audio_io_handle_t handle,
                           audio_devices_t devices,
                           audio_output_flags_t flags,
                           const audio_config_t &cfg,
                           audio_stream_out_t *&stream,
                           std::string bus_address);
    void close_output_stream(audio_stream_out_t &stream);
    int open_input_stream(audio_io_handle_t handle,
                          audio_devices_t devices,
                          const audio_config_t &cfg,
                          audio_stream_in_t *&stream,
                          audio_input_flags_t flags,
                          std::string bus_address,
                          audio_source_t source);
    void close_input_stream(audio_stream_in_t &stream);
    int get_microphones(struct audio_microphone_characteristic_t *mic_array,
                        size_t &mic_count) const;
    int dump(int fd) const;
    int set_master_mute(bool muted);
    int get_master_mute(bool &muted) const;
    int create_audio_patch(unsigned int,
                           const struct audio_port_config *,
                           unsigned int,
                           const struct audio_port_config *,
                           audio_patch_handle_t &handle);
    int release_audio_patch(audio_patch_handle_t handle);
    int get_audio_port(struct audio_port &port);
    int set_audio_port_config(const struct audio_port_config &cfg);
    int add_device_effect(audio_port_handle_t device, effect_handle_t effect);
    int remove_device_effect(audio_port_handle_t device, effect_handle_t effect);

    static uint32_t s_get_supported_devices(const struct audio_hw_device *);
    static int s_init_check(const audio_hw_device_t *);
    static int s_set_voice_volume(audio_hw_device_t *, float);
    static int s_set_master_volume(audio_hw_device_t *, float);
    static int s_get_master_volume(audio_hw_device_t *, float *);
    static int s_set_mode(audio_hw_device_t *, audio_mode_t);
    static int s_set_mic_mute(audio_hw_device_t *, bool);
    static int s_get_mic_mute(const audio_hw_device_t *, bool *);
    static int s_set_parameters(audio_hw_device_t *, const char *);
    static char* s_get_parameters(const audio_hw_device_t *, const char *);
    static size_t s_get_input_buffer_size(const audio_hw_device_t *, const audio_config_t *);
    static int s_open_output_stream(audio_hw_device_t *,
                                    audio_io_handle_t,
                                    audio_devices_t,
                                    audio_output_flags_t,
                                    audio_config_t *,
                                    audio_stream_out_t **,
                                    const char *);
    static void s_close_output_stream(audio_hw_device_t *, audio_stream_out_t *);
    static int s_open_input_stream(audio_hw_device_t *,
                                   audio_io_handle_t,
                                   audio_devices_t,
                                   struct audio_config *,
                                   struct audio_stream_in **,
                                   audio_input_flags_t,
                                   const char *,
                                   audio_source_t);
    static void s_close_input_stream(audio_hw_device_t *, audio_stream_in_t *);
    static int s_get_microphones(const struct audio_hw_device *,
                                 struct audio_microphone_characteristic_t *,
                                 size_t *);
    static int s_dump(const audio_hw_device_t *, int);
    static int s_set_master_mute(audio_hw_device_t *, bool);
    static int s_get_master_mute(audio_hw_device_t *, bool *);
    static int s_create_audio_patch(audio_hw_device_t *,
                                    unsigned int,
                                    const struct audio_port_config *,
                                    unsigned int,
                                    const struct audio_port_config *,
                                    audio_patch_handle_t *);
    static int s_release_audio_patch(audio_hw_device_t *, audio_patch_handle_t);
    static int s_get_audio_port(struct audio_hw_device *, struct audio_port *);
    static int s_set_audio_port_config(audio_hw_device_t *, const struct audio_port_config *);
    static int s_add_device_effect(struct audio_hw_device *,
                                   audio_port_handle_t,
                                   effect_handle_t);
    static int s_remove_device_effect(struct audio_hw_device *,
                                      audio_port_handle_t,
                                      effect_handle_t effect);
};
