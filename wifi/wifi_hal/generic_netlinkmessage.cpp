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

#include "generic_netlinkmessage.h"

#include "log.h"

#include <linux/netlink.h>
#include <linux/nl80211.h>
#include <linux/rtnetlink.h>
#include <sys/types.h>
#include <unistd.h>
#include <netlink/msg.h>
#include <string>
#include <memory>
#include <hardware_legacy/wifi_hal.h>
#include <hardware_legacy/rtt.h>
#include <netlink/genl/genl.h>

#include "rtt_utils.h"


using namespace ::rtt::utils;

GenericNetlinkMessage::GenericNetlinkMessage(
        struct nl_msg *msg,
        const enum nl80211_commands explectedReplyCmd)
    : mMsg(msg), mExpectedReplyCmd(explectedReplyCmd) {
}

static std::unique_ptr<GenericNetlinkMessage> GenericNetlinkMessage::createPmsrRequest(
        const int interfaceIndex,
        const int numRttConfig,
        const wifi_rtt_config rttConfig[]) {
    struct nl_msg *msg = nlmsg_alloc();

    wifi_error err = buildPmsrRequest(interfaceIndex,
                                      numRttConfig,
                                      rttConfig,
                                      msg);
    if (err) {
        nlmsg_free(msg);
        return nullptr;
    }

    return std::make_unique<GenericNetlinkMessage>(msg, NL80211_CMD_PEER_MEASUREMENT_RESULT);
}

std::unique_ptr<GenericNetlinkMessage>
        GenericNetlinkMessage::createRttCapabilitiesRequest(const int deviceIndex) {
    struct nl_msg *msg = nlmsg_alloc();

    wifi_error err = buildRttCapabilitiesRequest(deviceIndex);
    if (err) {
        nlmsg_free(msg);
        return nullptr;
    }

    return std::make_unique<GenericNetlinkMessage>(msg);
}

GenericNetlinkMessage::~GenericNetlinkMessage() {
    if (mMsg != NULL) {
        nlmsg_free(mMsg);
        mMsg = NULL;
    }
}

wifi_error GenericNetlinkMessage::parseRttResult(
        int *numResult, wifi_rtt_result **result) {
struct genlmsghdr *gnlh = genlmsg_hdr(nlmsg_hdr(mMsg));
    if (gnlh->cmd != NL80211_CMD_PEER_MEASUREMENT_RESULT) {
        ALOGE("Unexpected cmd for RTT result, expected=%d, actual=%d",
                NL80211_CMD_PEER_MEASUREMENT_RESULT, gnlh->cmd);
        return WIFI_ERROR_UNKNOWN;
    }

    struct nlattr *pmsr = nla_find(genlmsg_attrdata(mMsg, 0),
                                   genlmsg_attrlen(mMsg, 0),
                                   NL80211_ATTR_PEER_MEASUREMENTS);
    if (!pmsr) {
        ALOGE("RTT results are missing");
        return WIFI_ERROR_UNKNOWN;
    }

    return utils::parsePmsrResults(pmsr, numResult, result);
}

wifi_error GenericNetlinkMessage::parseRttCapabilities(
        wifi_rtt_capabilities *capabilities) {
	struct genlmsghdr *gnlh = genlmsg_hdr(nlmsg_hdr(mMsg));
    if (gnlh->cmd != NL80211_CMD_GET_WIPHY) {
        ALOGE("Unexpected cmd for RTT capabilities, expected=%d, actual=%d",
                NL80211_CMD_GET_WIPHY, gnlh->cmd);
        return WIFI_ERROR_UNKNOWN;
    }

    struct nlattr *pmsr = nla_find(genlmsg_attrdata(mMsg, 0),
                                   genlmsg_attrlen(mMsg, 0),
                                   NL80211_ATTR_PEER_MEASUREMENTS);
    if (!pmsr) {
        ALOGE("RTT capabilities are missing");
        return WIFI_ERROR_UNKNOWN;
    }

    return utils::parseRttCapabilities(pmsr, capabilities);
}