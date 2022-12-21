/*
 * Copyright 2023 The Android Open Source Project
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
#include "pmsr_utils.h"

#include <memory>
#include <string>
#include <unistd.h>

#include <linux/netlink.h>
#include <linux/nl80211.h>
#include <linux/rtnetlink.h>
#include <netlink/genl/genl.h>
#include <netlink/msg.h>

#include <hardware_legacy/rtt.h>
#include <hardware_legacy/wifi_hal.h>

GenericNetlinkMessage::GenericNetlinkMessage(
        nl_msg* msg, const nl80211_commands explectedReplyCmd)
    : mMsg(msg), mExpectedReplyCmd(explectedReplyCmd) {
}

std::unique_ptr<GenericNetlinkMessage>
GenericNetlinkMessage::createPmsrRequest(const int interfaceIndex,
                                         const int family,
                                         const int numRttConfig,
                                         const wifi_rtt_config rttConfig[]) {
    nl_msg* msg = nlmsg_alloc();

    wifi_error err = pmsr::utils::buildPmsrRequest(interfaceIndex, family,
                                                   numRttConfig, rttConfig,
                                                   msg);
    if (err) {
        nlmsg_free(msg);
        return nullptr;
    }

    return std::make_unique<GenericNetlinkMessage>(
            msg, NL80211_CMD_PEER_MEASUREMENT_RESULT);
}

std::unique_ptr<GenericNetlinkMessage>
GenericNetlinkMessage::createPmsrCapabilitiesRequest(const int deviceIndex,
                                                     const int family) {
    nl_msg* msg = nlmsg_alloc();

    wifi_error err =
            pmsr::utils::buildPmsrCapabilitiesRequest(deviceIndex, family, msg);
    if (err) {
        nlmsg_free(msg);
        return nullptr;
    }

    return std::make_unique<GenericNetlinkMessage>(msg);
}

GenericNetlinkMessage::~GenericNetlinkMessage() {
    if (mMsg) {
        nlmsg_free(mMsg);
        mMsg = nullptr;
    }
}

wifi_error GenericNetlinkMessage::parsePmsrResult(RttResult* result) {
    genlmsghdr* gnlh = utils::getHeader(mMsg);
    if (gnlh->cmd != NL80211_CMD_PEER_MEASUREMENT_RESULT) {
        ALOGE("Unexpected cmd for RTT result, expected=%d, actual=%d",
              NL80211_CMD_PEER_MEASUREMENT_RESULT, gnlh->cmd);
        return WIFI_ERROR_UNKNOWN;
    }

    nlattr* pmsr = nla_find(genlmsg_attrdata(gnlh, 0), genlmsg_attrlen(gnlh, 0),
                            NL80211_ATTR_PEER_MEASUREMENTS);
    if (!pmsr) {
        ALOGE("RTT results are missing");
        return WIFI_ERROR_UNKNOWN;
    }

    return pmsr::utils::parsePmsrResults(pmsr, result);
}

wifi_error GenericNetlinkMessage::parsePmsrCapabilities(
        wifi_rtt_capabilities* capabilities) {
    genlmsghdr* gnlh = genlmsg_hdr(nlmsg_hdr(mMsg));
    if (gnlh->cmd != NL80211_CMD_GET_WIPHY) {
        ALOGE("Unexpected cmd for RTT capabilities, expected=%d, actual=%d",
              NL80211_CMD_GET_WIPHY, gnlh->cmd);
        return WIFI_ERROR_UNKNOWN;
    }

    nlattr* pmsr = nla_find(genlmsg_attrdata(gnlh, 0), genlmsg_attrlen(gnlh, 0),
                            NL80211_ATTR_PEER_MEASUREMENTS);
    if (!pmsr) {
        ALOGE("RTT capabilities are missing");
        return WIFI_ERROR_UNKNOWN;
    }

    return pmsr::utils::parsePmsrCapabilities(pmsr, capabilities);
}