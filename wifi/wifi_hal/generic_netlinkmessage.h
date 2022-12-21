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
#include <linux/genetlink.h>
#include <linux/netlink.h>
#include <linux/nl80211.h>
#include <memory>
#include <netlink/msg.h>
#include <stdint.h>
#include <type_traits>
#include <vector>

#include <android-base/macros.h>

#include "pmsr_utils.h"
#include "utils.h"

class GenericNetlinkMessage {
public:
    static std::unique_ptr<GenericNetlinkMessage>
    createPmsrRequest(const int interfaceIndex, const int family,
                      const int numRttConfig,
                      const wifi_rtt_config rttConfig[]);
    static std::unique_ptr<GenericNetlinkMessage>
    createPmsrCapabilitiesRequest(const int deviceIndex, const int family);

    GenericNetlinkMessage(nl_msg* msg,
                          const nl80211_commands explectedReplyCmd);
    GenericNetlinkMessage(nl_msg* msg)
        : GenericNetlinkMessage(msg, NL80211_CMD_UNSPEC) {
    }
    ~GenericNetlinkMessage();

    wifi_error handleMessage();

    wifi_error parsePmsrResult(RttResult* rttResults);
    wifi_error parsePmsrCapabilities(wifi_rtt_capabilities* capabilities);

    nl80211_commands getCmd() const {
        return static_cast<nl80211_commands>(utils::getHeader(mMsg)->cmd);
    }

    nl80211_commands getExpectedReplyCmd() const {
        return mExpectedReplyCmd;
    }

    nl_msg* getNlMessage() {
        return mMsg;
    }

private:
    GenericNetlinkMessage(const nl_msg* msg,
                          const enum nl80211_commands explectedReplyCmd);

    nl_msg* mMsg;
    const nl80211_commands mExpectedReplyCmd;

    DISALLOW_COPY_AND_ASSIGN(GenericNetlinkMessage);
};