/*
 * Copyright 2022 The Android Open Source Project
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

#include <linux/nl80211.h>
#include <hardware_legacy/wifi_hal.h>
#include <hardware_legacy/rtt.h>
#include <memory>
#include <vector>

#define u8(num) (uint8_t (num))
#define u16(num) (uint16_t (num))
#define u32(num) (uint32_t (num))

namespace rtt {
namespace utils {

struct RttResultDeleter;

wifi_error buildPmsrRequest(const int interfaceIndex,
                            const int numRttConfigs,
                            const wifi_rtt_config rttConfigs[],
                            struct nl_msg *request);

wifi_error parsePmsrResults(const struct nlattr *result,
                            std::unique_ptr<std::vector<wifi_rtt_result>, RttResultDeleter> *rttResults);

wifi_error buildPmsrCapabilitiesRequest(
        const int deviceIndex,
        struct nl_msg *request);

wifi_error parsePmsrCapabilities(
        const struct nlattr *pmsr, // attr[NL80211_ATTR_PEER_MEASUREMENT]
        wifi_rtt_capabilities *capabilities);

}  // namespace rtt
}  // namespace utils