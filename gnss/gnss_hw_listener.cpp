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
#include <string>
#include "gnss_hw_listener.h"

namespace goldfish {

GnssHwListener::GnssHwListener(const DataSink* sink): m_sink(sink) {
    m_buffer.reserve(256);
}

void GnssHwListener::reset() {
    m_buffer.clear();
}

void GnssHwListener::consume(char c) {
    if (c == '$' || !m_buffer.empty()) {
        m_buffer.push_back(c);
    }
    if (c == '\n') {
        parse(m_buffer.data(), m_buffer.size());
        m_buffer.clear();
    } else if (m_buffer.size() >= 1024) {
        m_buffer.clear();
        ALOGW("%s:%d buffer was too long, dropped", __func__, __LINE__);
    }
}

void GnssHwListener::parse(const char* msg, size_t size) {
    m_sink->gnssNmea(1585700035, hidl_string(msg, size));

    std::string s(msg, size);
    ALOGE("rkir555 %s:%d msg='%s'", __func__, __LINE__, s.c_str());
}

}  // namespace goldfish
