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

#include <hardware_legacy/rtt.h>
#include <hardware_legacy/wifi_hal.h>
#include <linux/nl80211.h>
#include <memory>
#include <netlink-private/types.h>
#include <vector>

#define u8(num) (uint8_t(num))
#define u16(num) (uint16_t(num))
#define u32(num) (uint32_t(num))

struct RttResult {
    ~RttResult() {
        for (auto i = mResults.begin(); i != mResults.end(); i++) {
            delete i->LCI;
            i->LCI = nullptr;
            delete i->LCR;
            i->LCR = nullptr;
        }
    }

    std::vector<wifi_rtt_result> mResults;
};

// PMSR (Peer measurement) represents generic measurement between STAs,
// and FTM (Fine time measurement, or Flight time measurement) is the one and
// only one PMSR in the Kernel.
// FTM measures RTT (Round trip time), and distances can be calculated with it.
namespace pmsr {
namespace utils {

wifi_error
buildPmsrRequest(const int interfaceIndex, const int family,
                 const int numRttConfigs, const wifi_rtt_config rttConfigs[],
                 nl_msg* request);

wifi_error parsePmsrResults(nlattr* result, RttResult* rttResults);

wifi_error buildPmsrCapabilitiesRequest(const int deviceIndex, const int family,
                                        nl_msg* request);

wifi_error
parsePmsrCapabilities(nlattr* pmsr, // attr[NL80211_ATTR_PEER_MEASUREMENT]
                      wifi_rtt_capabilities* capabilities);

} // namespace utils
} // namespace pmsr