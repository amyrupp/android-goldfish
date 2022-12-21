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

#include <stdint.h>
#include <type_traits>
#include <vector>
#include <linux/netlink.h>
#include <linux/genetlink.h>
#include <linux/nl80211.h>
#include <netlink/msg.h>
#include <hardware_legacy/wifi_hal.h>
#include <hardware_legacy/rtt.h>
#include <linux/netlink.h>
#include <memory>

#include "rtt_utils.h"

class GenericNetlinkMessage {
public:
    static std::unique_ptr<GenericNetlinkMessage>
            createPmsrRequest(const int interfaceIndex,
                              const int numRttConfig,
                              const wifi_rtt_config **rttConfig);
    static std::unique_ptr<GenericNetlinkMessage>
            createRttCapabilitiesRequest(const int deviceIndex);

    GenericNetlinkMessage(const struct nl_msg *msg)
        : GenericNetlinkMessage(msg, NL80211_CMD_UNSPEC) { }
    ~GenericNetlinkMessage();

    wifi_error handleMessage();    

    wifi_error parseRttResult(int *numResult,
                              std::unique_ptr<std::vector<wifi_rtt_result>, rtt::utils::RttResultDeleter> *result);
    wifi_error parseRttCapabilities(wifi_rtt_capabilities *capabilities);

    enum nl80211_commands getCmd() const {
       	struct genlmsghdr *gnlh = (struct genlmsghdr*) nlmsg_data(nlmsg_hdr(mMsg));
        return (enum nl80211_commands) gnlh->cmd;
    }
    enum nl80211_commands getExpectedReplyCmd() const { return mExpectedReplyCmd; }
    struct nl_msg *getNlMessage() const { return mMsg; }

private:
    GenericNetlinkMessage(const GenericNetlinkMessage&) = delete;
    GenericNetlinkMessage& operator=(const GenericNetlinkMessage&) = delete;
    GenericNetlinkMessage(const struct nl_msg *msg,
                          const enum nl80211_commands explectedReplyCmd);

    struct nl_msg *mMsg;
    const enum nl80211_commands mExpectedReplyCmd;
};