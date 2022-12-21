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

#include "pmsr_utils.h"

#include "log.h"

#include <algorithm>
#include <errno.h>
#include <linux/nl80211.h>
#include <math.h>
#include <net/ethernet.h>
#include <netlink/attr.h>
#include <netlink/genl/genl.h>
#include <stdlib.h>

#define NLA_POLICY_ETH_ADDR                                                    \
    { .type = NLA_BINARY, .minlen = ETH_ALEN, .maxlen = ETH_ALEN }
#define BIT(x) (1 << (x))
#define CONTAIN_BIT(x, y) ((x)&BIT(y))
#define CONTAIN_BIT_THEN(x, y, z) (CONTAIN_BIT(x, y) ? (int)(z) : 0)

namespace pmsr {
namespace utils {

static const long LIGHT_SPEED_IN_MM_PER_PS = 299792458L;

static const struct nla_policy RATE_INFO_POLICY[NL80211_RATE_INFO_MAX + 1] = {
    [NL80211_RATE_INFO_BITRATE] = { .type = NLA_U16 },
    [NL80211_RATE_INFO_BITRATE32] = { .type = NLA_U32 },
    [NL80211_RATE_INFO_MCS] = { .type = NLA_U8 },
    [NL80211_RATE_INFO_40_MHZ_WIDTH] = { .type = NLA_FLAG },
    [NL80211_RATE_INFO_SHORT_GI] = { .type = NLA_FLAG },
};

static const struct nla_policy FTM_RESULT_POLICY[NL80211_PMSR_FTM_RESP_ATTR_MAX +
                                                 1] = {
    [NL80211_PMSR_FTM_RESP_ATTR_FAIL_REASON] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_RESP_ATTR_BURST_INDEX] = { .type = NLA_U16 },
    [NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_ATTEMPTS] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_SUCCESSES] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_RESP_ATTR_BUSY_RETRY_TIME] = { .type = NLA_U8 },
    [NL80211_PMSR_FTM_RESP_ATTR_NUM_BURSTS_EXP] = { .type = NLA_U8 },
    [NL80211_PMSR_FTM_RESP_ATTR_BURST_DURATION] = { .type = NLA_U8 },
    [NL80211_PMSR_FTM_RESP_ATTR_FTMS_PER_BURST] = { .type = NLA_U8 },
    [NL80211_PMSR_FTM_RESP_ATTR_RSSI_AVG] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_RESP_ATTR_RSSI_SPREAD] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_RESP_ATTR_TX_RATE] = { .type = NLA_NESTED },
    [NL80211_PMSR_FTM_RESP_ATTR_RX_RATE] = { .type = NLA_NESTED },
    [NL80211_PMSR_FTM_RESP_ATTR_RTT_AVG] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_RTT_VARIANCE] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_RTT_SPREAD] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_DIST_AVG] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_DIST_VARIANCE] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_DIST_SPREAD] = { .type = NLA_U64 },
    [NL80211_PMSR_FTM_RESP_ATTR_LCI] = { .type = NLA_STRING },
    [NL80211_PMSR_FTM_RESP_ATTR_CIVICLOC] = { .type = NLA_STRING },
};

static const struct nla_policy
        PMSR_RESP_POLICY[NL80211_PMSR_RESP_ATTR_MAX + 1] = {
            [NL80211_PMSR_RESP_ATTR_STATUS] = { .type = NLA_U32 },
            [NL80211_PMSR_RESP_ATTR_HOST_TIME] = { .type = NLA_U64 },
            [NL80211_PMSR_RESP_ATTR_AP_TSF] = { .type = NLA_U64 },
            [NL80211_PMSR_RESP_ATTR_FINAL] = { .type = NLA_FLAG },
        };

static const struct nla_policy
        PMSR_PEER_RESULT_POLICY[NL80211_PMSR_PEER_ATTR_MAX + 1] = {
            [NL80211_PMSR_PEER_ATTR_ADDR] = NLA_POLICY_ETH_ADDR,
            [NL80211_PMSR_PEER_ATTR_RESP] = { .type = NLA_NESTED },
        };

static const struct nla_policy FTM_CAPA_POLICY[NL80211_PMSR_FTM_CAPA_ATTR_MAX +
                                               1] = {
    [NL80211_PMSR_FTM_CAPA_ATTR_ASAP] = { .type = NLA_FLAG },
    [NL80211_PMSR_FTM_CAPA_ATTR_NON_ASAP] = { .type = NLA_FLAG },
    [NL80211_PMSR_FTM_CAPA_ATTR_REQ_LCI] = { .type = NLA_FLAG },
    [NL80211_PMSR_FTM_CAPA_ATTR_REQ_CIVICLOC] = { .type = NLA_FLAG },
    [NL80211_PMSR_FTM_CAPA_ATTR_PREAMBLES] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_CAPA_ATTR_BANDWIDTHS] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_CAPA_ATTR_MAX_BURSTS_EXPONENT] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_CAPA_ATTR_MAX_FTMS_PER_BURST] = { .type = NLA_U32 },
    [NL80211_PMSR_FTM_CAPA_ATTR_TRIGGER_BASED] = { .type = NLA_FLAG },
    [NL80211_PMSR_FTM_CAPA_ATTR_NON_TRIGGER_BASED] = { .type = NLA_FLAG },
};

static const struct nla_policy PMSR_CAPA_POLICY[NL80211_PMSR_ATTR_MAX + 1] = {
    [NL80211_PMSR_ATTR_MAX_PEERS] = { .type = NLA_U32 },
    [NL80211_PMSR_ATTR_REPORT_AP_TSF] = { .type = NLA_FLAG },
    [NL80211_PMSR_ATTR_RANDOMIZE_MAC_ADDR] = { .type = NLA_FLAG },
    [NL80211_PMSR_ATTR_TYPE_CAPA] = { .type = NLA_NESTED },
};

static nl80211_preamble convertToNl80211Preamble(wifi_rtt_preamble preamble) {
    switch (preamble) {
        case WIFI_RTT_PREAMBLE_LEGACY: return NL80211_PREAMBLE_LEGACY;
        case WIFI_RTT_PREAMBLE_HT: return NL80211_PREAMBLE_HT;
        case WIFI_RTT_PREAMBLE_VHT: return NL80211_PREAMBLE_VHT;
        case WIFI_RTT_PREAMBLE_HE: return NL80211_PREAMBLE_HE;
        // TODO(b/263231083): Upstream NL80211_PREAMBLE_EHT
        //                    Note: EHT doesn't declared by IEEE 802.11
        //                    9.4.2.167 Fine Timing Measurement Parameters
        //                    element.
        default: return NL80211_PREAMBLE_LEGACY;
    }
}

static byte convertToWifiRttPreamblesSupport(byte preamble) {
    byte rtt_preamble = 0;

    rtt_preamble |= CONTAIN_BIT_THEN(preamble, NL80211_PREAMBLE_LEGACY,
                                     WIFI_RTT_PREAMBLE_LEGACY);
    rtt_preamble |= CONTAIN_BIT_THEN(preamble, NL80211_PREAMBLE_HT,
                                     WIFI_RTT_PREAMBLE_HT);
    rtt_preamble |= CONTAIN_BIT_THEN(preamble, NL80211_PREAMBLE_VHT,
                                     WIFI_RTT_PREAMBLE_VHT);
    rtt_preamble |= CONTAIN_BIT_THEN(preamble, NL80211_PREAMBLE_HE,
                                     WIFI_RTT_PREAMBLE_HE);
    // TODO(b/263231258): Handle NL80211_PREAMBLE_DMG

    return rtt_preamble;
}

static byte convertToWifiRttBandwidthsSupport(byte bw) {
    byte rtt_bw = 0;

    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_5, WIFI_RTT_BW_5);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_10, WIFI_RTT_BW_10);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_20, WIFI_RTT_BW_20);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_40, WIFI_RTT_BW_40);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_80, WIFI_RTT_BW_80);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_160, WIFI_RTT_BW_160);
    rtt_bw |= CONTAIN_BIT_THEN(bw, NL80211_CHAN_WIDTH_320, WIFI_RTT_BW_320);

    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_20_NOHT
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_80P80
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_1
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_2
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_4
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_8
    // TODO(b/263231258): Handle NL80211_CHAN_WIDTH_16

    return rtt_bw;
}

static nl80211_chan_width convertToNl80211ChanWidth(wifi_channel_width width) {
    switch (width) {
        case WIFI_CHAN_WIDTH_20: return NL80211_CHAN_WIDTH_20;
        case WIFI_CHAN_WIDTH_40: return NL80211_CHAN_WIDTH_40;
        case WIFI_CHAN_WIDTH_80: return NL80211_CHAN_WIDTH_80;
        case WIFI_CHAN_WIDTH_160: return NL80211_CHAN_WIDTH_160;
        case WIFI_CHAN_WIDTH_80P80: return NL80211_CHAN_WIDTH_80P80;
        case WIFI_CHAN_WIDTH_5: return NL80211_CHAN_WIDTH_5;
        case WIFI_CHAN_WIDTH_10: return NL80211_CHAN_WIDTH_10;
        case WIFI_CHAN_WIDTH_320: return NL80211_CHAN_WIDTH_320;
        default:
            // TODO(b/263231083): Upstream WIFI_CHAN_WIDTH_INVALID
            return NL80211_CHAN_WIDTH_20;
    }
}

static wifi_error
buildFtmRequest(const wifi_rtt_config& rttConfig, nl_msg* request) {
    nlattr* ftm = nla_nest_start(request, NL80211_PMSR_TYPE_FTM);
    if (!request) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    // TODO(b/263231083): Upstream wifi_rtt_config.wifi_rtt_type type
    //                    (1-sided vs 2-sided)
    // TODO(b/263231083): Upstream wifi_rtt_config.num_retries_per_rtt_frame
    //                    Number of retries for a failed RTT frame, 1-sided only
    // TODO(b/263231083): Upstream wifi_rtt_config.rtt_peer_type peer
    //                    Hint for peer device (STA, P2P, AP) (optional)
    // TODO(b/263231083): Upstream wifi_rtt_config.bw
    // TODO(b/263231258): Support NL80211_PMSR_FTM_REQ_ATTR_ASAP
    // TODO(b/263231258): Support NL80211_PMSR_FTM_REQ_ATTR_TRIGGER_BASED
    // TODO(b/263231258): Support NL80211_PMSR_FTM_REQ_ATTR_NON_TRIGGER_BASED
    // TODO(b/263231258): Support NL80211_PMSR_FTM_REQ_ATTR_LMR_FEEDBACK
    // TODO(b/263231258): Support NL80211_PMSR_FTM_REQ_ATTR_BSS_COLOR

    if (nla_put_u32(request, NL80211_PMSR_FTM_REQ_ATTR_PREAMBLE,
                    convertToNl80211Preamble(rttConfig.preamble))) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u16(request, NL80211_PMSR_FTM_REQ_ATTR_BURST_PERIOD,
                    rttConfig.burst_period)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (rttConfig.LCI_request &&
        nla_put_flag(request, NL80211_PMSR_FTM_REQ_ATTR_REQUEST_LCI)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (rttConfig.LCR_request &&
        nla_put_flag(request, NL80211_PMSR_FTM_REQ_ATTR_REQUEST_CIVICLOC)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u8(request, NL80211_PMSR_FTM_REQ_ATTR_NUM_BURSTS_EXP,
                   rttConfig.num_burst)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u8(request, NL80211_PMSR_FTM_REQ_ATTR_BURST_DURATION,
                   rttConfig.burst_duration)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u8(request, NL80211_PMSR_FTM_REQ_ATTR_FTMS_PER_BURST,
                   rttConfig.num_frames_per_burst)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u8(request, NL80211_PMSR_FTM_REQ_ATTR_NUM_FTMR_RETRIES,
                   rttConfig.num_retries_per_ftmr)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    if (nla_put_u8(request, NL80211_PMSR_FTM_REQ_ATTR_BURST_DURATION,
                   rttConfig.burst_duration)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    nla_nest_end(request, ftm);

    return WIFI_SUCCESS;
}

static wifi_error
buildChandefRequest(const wifi_rtt_config& rttConfig, nl_msg* request) {
    if (nla_put_u32(request, NL80211_ATTR_WIPHY_FREQ,
                    rttConfig.channel.center_freq))
        return WIFI_ERROR_OUT_OF_MEMORY;
    // TODO(b/263231258): Support NL80211_ATTR_WIPHY_FREQ_OFFSET, instead of
    // placeholder.
    //                    see: ieee80211_channel_to_khz() for its definition.
    if (nla_put_u32(request, NL80211_ATTR_WIPHY_FREQ_OFFSET, 0)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    nl80211_chan_width width =
            convertToNl80211ChanWidth(rttConfig.channel.width);
    if (width == NL80211_CHAN_WIDTH_20_NOHT || width == NL80211_CHAN_WIDTH_20 ||
        width == NL80211_CHAN_WIDTH_40) {
        nl80211_channel_type channel_type;
        switch (width) {
            case NL80211_CHAN_WIDTH_20_NOHT:
                channel_type = NL80211_CHAN_NO_HT;
                break;
            case NL80211_CHAN_WIDTH_20: channel_type = NL80211_CHAN_HT20; break;
            case NL80211_CHAN_WIDTH_40:
                channel_type = (rttConfig.channel.center_freq0 >
                                rttConfig.channel.center_freq)
                                       ? NL80211_CHAN_HT40PLUS
                                       : NL80211_CHAN_HT40MINUS;
                break;
            default:
                // internal error
                return WIFI_ERROR_UNKNOWN;
        }
        nla_put_u32(request, NL80211_ATTR_WIPHY_CHANNEL_TYPE, channel_type);
    }

    if (nla_put_u32(request, NL80211_ATTR_CHANNEL_WIDTH, width)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    if (nla_put_u32(request, NL80211_ATTR_CENTER_FREQ1,
                    rttConfig.channel.center_freq0)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    if (rttConfig.channel.center_freq1 &&
        nla_put_u32(request, NL80211_ATTR_CENTER_FREQ2,
                    rttConfig.channel.center_freq1)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    return WIFI_SUCCESS;
}

static wifi_error
buildPmsrRequest(const wifi_rtt_config& rttConfig, nl_msg* request) {
    nlattr* peer;
    nlattr* chandef;
    nlattr* req;
    nlattr* data;

    peer = nla_nest_start(request, NL80211_PMSR_ATTR_PEERS);
    if (!peer)
        return WIFI_ERROR_OUT_OF_MEMORY;

    if (nla_put(request, NL80211_PMSR_PEER_ATTR_ADDR, ETH_ALEN, rttConfig.addr))
        return WIFI_ERROR_OUT_OF_MEMORY;

    chandef = nla_nest_start(request, NL80211_PMSR_PEER_ATTR_CHAN);
    if (!chandef)
        return WIFI_ERROR_OUT_OF_MEMORY;

    wifi_error err = buildChandefRequest(rttConfig, request);
    if (err)
        return err;

    nla_nest_end(request, chandef);

    req = nla_nest_start(request, NL80211_PMSR_PEER_ATTR_REQ);
    if (!req) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }
    // TODO(b/263231258): Support NL80211_PMSR_REQ_ATTR_GET_AP_TSF

    data = nla_nest_start(request, NL80211_PMSR_REQ_ATTR_DATA);
    if (!data) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    err = buildFtmRequest(rttConfig, request);
    if (err)
        return err;

    nla_nest_end(request, data);
    nla_nest_end(request, req);
    nla_nest_end(request, peer);

    return WIFI_SUCCESS;
}

wifi_error
buildPmsrRequest(const int interfaceIndex, const int family,
                 const int numRttConfigs, const wifi_rtt_config rttConfigs[],
                 nl_msg* request) {
    if (!genlmsg_put(request, NL_AUTO_PORT, NL_AUTO_SEQ, family, 0,
                     NLM_F_REQUEST, NL80211_CMD_PEER_MEASUREMENT_START, 0)) {
        return WIFI_ERROR_UNKNOWN;
    }

    if (nla_put_u32(request, NL80211_ATTR_IFINDEX, interfaceIndex)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    nlattr* pmsr = nla_nest_start(request, NL80211_ATTR_PEER_MEASUREMENTS);
    if (!pmsr) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    // TODO(b/263231083): Upstream rtt_one_sided_supported
    // TODO(b/263231258): Support NL80211_ATTR_TIMEOUT
    // TODO(b/263231258): Support NL80211_ATTR_MAC and NL80211_ATTR_MAC_MASK
    //                    for mac randomization.

    wifi_error err;
    for (int i = 0; i < numRttConfigs; i++) {
        err = buildPmsrRequest(rttConfigs[i], request);
        if (err)
            return err;
    }

    nla_nest_end(request, pmsr);

    return WIFI_SUCCESS;
}

static wifi_rtt_status
convertPmsrStatusToWifiRttStatus(nl80211_peer_measurement_status status) {
    switch (status) {
        case NL80211_PMSR_STATUS_SUCCESS: return RTT_STATUS_SUCCESS;
        case NL80211_PMSR_STATUS_REFUSED: return RTT_STATUS_FAILURE;
        case NL80211_PMSR_STATUS_TIMEOUT: return RTT_STATUS_FAIL_TM_TIMEOUT;
        case NL80211_PMSR_STATUS_FAILURE: return RTT_STATUS_FAILURE;
        default: return RTT_STATUS_FAILURE;
    }
}

static wifi_rtt_status convertPmsrFailReasonToWifiRttStatus(
        nl80211_peer_measurement_ftm_failure_reasons reason) {
    // TODO(b/263231083): Upstream RTT_STATUS_FAIL_NOT_SCHEDULED_YET
    // TODO(b/263231083): Upstream RTT_STATUS_ABORTED
    // TODO(b/263231083): Upstream RTT_STATUS_FAIL_PROTOCOL
    // TODO(b/263231083): Upstream RTT_STATUS_FAIL_SCHEDULE
    // TODO(b/263231083): Upstream RTT_STATUS_INVALID_REQ
    // TODO(b/263231083): Upstream RTT_STATUS_NO_WIFI
    // TODO(b/263231083): Upstream RTT_STATUS_NAN_RANGING_PROTOCOL_FAILURE
    // TODO(b/263231083): Upstream
    // RTT_STATUS_NAN_RANGING_CONCURRENCY_NOT_SUPPORTED
    switch (reason) {
        case NL80211_PMSR_FTM_FAILURE_UNSPECIFIED: return RTT_STATUS_FAILURE;
        case NL80211_PMSR_FTM_FAILURE_NO_RESPONSE:
            return RTT_STATUS_FAIL_NO_RSP;
        case NL80211_PMSR_FTM_FAILURE_REJECTED: return RTT_STATUS_FAIL_REJECTED;
        case NL80211_PMSR_FTM_FAILURE_WRONG_CHANNEL:
            return RTT_STATUS_FAIL_AP_ON_DIFF_CHANNEL;
        case NL80211_PMSR_FTM_FAILURE_PEER_NOT_CAPABLE:
            return RTT_STATUS_FAIL_NO_CAPABILITY;
        case NL80211_PMSR_FTM_FAILURE_INVALID_TIMESTAMP:
            return RTT_STATUS_FAIL_INVALID_TS;
        case NL80211_PMSR_FTM_FAILURE_PEER_BUSY:
            return RTT_STATUS_FAIL_BUSY_TRY_LATER;
        case NL80211_PMSR_FTM_FAILURE_BAD_CHANGED_PARAMS:
            return RTT_STATUS_FAIL_FTM_PARAM_OVERRIDE;
        default: return RTT_STATUS_FAILURE;
    }
}

static wifi_error parseWifiRate(nlattr* rateAttr, wifi_rate* rate) {
    nlattr* tb[NL80211_RATE_INFO_MAX + 1];

    if (nla_parse_nested(tb, NL80211_RATE_INFO_MAX, rateAttr,
                         RATE_INFO_POLICY)) {
        return WIFI_ERROR_INVALID_ARGS;
    }

    if (tb[NL80211_RATE_INFO_BITRATE32]) {
        rate->bitrate = nla_get_u32(tb[NL80211_RATE_INFO_BITRATE32]);
    } else if (tb[NL80211_RATE_INFO_BITRATE]) {
        rate->bitrate = nla_get_u16(tb[NL80211_RATE_INFO_BITRATE]);
    } else {
        return WIFI_ERROR_INVALID_ARGS;
    }

    // TODO(b/263231083): Upstream 10 Mhz case
    if (tb[NL80211_RATE_INFO_5_MHZ_WIDTH] ||
        tb[NL80211_RATE_INFO_10_MHZ_WIDTH]) {
        // TODO(b/263231258): Support NL80211_RATE_INFO_5_MHZ_WIDTH
        // TODO(b/263231258): Support NL80211_RATE_INFO_10_MHZ_WIDTH
        return WIFI_ERROR_NOT_SUPPORTED;
    } else if (tb[NL80211_RATE_INFO_40_MHZ_WIDTH]) {
        rate->bw = 1; // 40Mhz
    } else if (tb[NL80211_RATE_INFO_80_MHZ_WIDTH]) {
        rate->bw = 2; // 80Mhz
    } else if (tb[NL80211_RATE_INFO_160_MHZ_WIDTH]) {
        rate->bw = 3; // 160Mhz
    } else if (tb[NL80211_RATE_INFO_320_MHZ_WIDTH]) {
        rate->bw = 4; // 320Mhz
    } else {
        return WIFI_ERROR_INVALID_ARGS;
    }

    // TODO(b/263231083): Upstream OFDM, CCK support
    if (tb[NL80211_RATE_INFO_MCS]) {
        rate->preamble = 2; // HT
        rate->rateMcsIdx = nla_get_u8(tb[NL80211_RATE_INFO_MCS]);
        // TODO(b/263231083): Upstream nsss value for HT.
        rate->nss = 0;
    } else if (tb[NL80211_RATE_INFO_VHT_MCS]) {
        rate->preamble = 3; // VHT
        rate->rateMcsIdx = nla_get_u8(tb[NL80211_RATE_INFO_VHT_MCS]);
        rate->nss = nla_get_u8(tb[NL80211_RATE_INFO_VHT_NSS]);
    } else if (tb[NL80211_RATE_INFO_HE_MCS]) {
        rate->preamble = 4; // HE
        rate->rateMcsIdx = nla_get_u8(tb[NL80211_RATE_INFO_HE_MCS]);
        rate->nss = nla_get_u8(tb[NL80211_RATE_INFO_HE_NSS]);
    } else if (tb[NL80211_RATE_INFO_EHT_MCS]) {
        rate->preamble = 5; // EHT
        rate->rateMcsIdx = nla_get_u8(tb[NL80211_RATE_INFO_EHT_MCS]);
        rate->nss = nla_get_u8(tb[NL80211_RATE_INFO_EHT_NSS]);
    } else {
        return WIFI_ERROR_INVALID_ARGS;
    }

    return WIFI_SUCCESS;
}

static wifi_error parseFtmResult(nlattr* ftm, wifi_rtt_result* rttResult) {
    nlattr* tb[NL80211_PMSR_FTM_RESP_ATTR_MAX + 1];
    int err = nla_parse_nested(tb, NL80211_PMSR_FTM_RESP_ATTR_MAX, ftm,
                               FTM_RESULT_POLICY);
    if (err)
        return WIFI_ERROR_INVALID_ARGS;

    // TODO(b/263231083): Upstream wifi_rtt_type (RTT_TYPE_1_SIDED vs
    // RTT_TYPE_2_SIDED)
    rttResult->type = RTT_TYPE_2_SIDED;

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_FAIL_REASON]) {
        // Ignore previously set status from parsePmsrResp()
        nl80211_peer_measurement_ftm_failure_reasons failReason =
                static_cast<nl80211_peer_measurement_ftm_failure_reasons>(
                        nla_get_u32(
                                tb[NL80211_PMSR_FTM_RESP_ATTR_FAIL_REASON]));
        rttResult->status = convertPmsrFailReasonToWifiRttStatus(failReason);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_ATTEMPTS]) {
        rttResult->measurement_number =
                nla_get_u32(tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_ATTEMPTS]);
    } else {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->measurement_number = 1;
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_BURST_INDEX]) {
        unsigned index = static_cast<unsigned>(
                nla_get_u16(tb[NL80211_PMSR_FTM_RESP_ATTR_BURST_INDEX]));
        rttResult->burst_num =
                std::max(index, rttResult->measurement_number - 1);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_SUCCESSES]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->success_number =
                nla_get_u32(tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_FTMR_SUCCESSES]);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_BUSY_RETRY_TIME]) {
        rttResult->retry_after_duration =
                nla_get_u8(tb[NL80211_PMSR_FTM_RESP_ATTR_BUSY_RETRY_TIME]);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_BURSTS_EXP])
        rttResult->negotiated_burst_num =
                nla_get_u8(tb[NL80211_PMSR_FTM_RESP_ATTR_NUM_BURSTS_EXP]);

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_BURST_DURATION])
        rttResult->burst_duration =
                nla_get_u8(tb[NL80211_PMSR_FTM_RESP_ATTR_BURST_DURATION]);

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_FTMS_PER_BURST])
        rttResult->number_per_burst_peer =
                nla_get_u8(tb[NL80211_PMSR_FTM_RESP_ATTR_FTMS_PER_BURST]);

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RSSI_AVG]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->rssi = nla_get_s32(tb[NL80211_PMSR_FTM_RESP_ATTR_RSSI_AVG]);
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RSSI_SPREAD]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->rssi_spread =
                nla_get_s32(tb[NL80211_PMSR_FTM_RESP_ATTR_RSSI_SPREAD]);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_TX_RATE]) {
        parseWifiRate(tb[NL80211_PMSR_FTM_RESP_ATTR_TX_RATE],
                      &rttResult->tx_rate);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RX_RATE]) {
        parseWifiRate(tb[NL80211_PMSR_FTM_RESP_ATTR_RX_RATE],
                      &rttResult->rx_rate);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_AVG]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->distance_mm =
                nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_AVG]);
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_VARIANCE]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->distance_sd_mm =
                sqrt(nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_VARIANCE]));
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_SPREAD]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->distance_spread_mm =
                sqrt(nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_DIST_SPREAD]));
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_AVG]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->rtt = nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_AVG]);
    } else if (rttResult->distance_mm > 0) {
        // Wi-Fi HAL require RTT while distance is optional. Calculate if
        // possible.
        rttResult->rtt = rttResult->distance_mm / LIGHT_SPEED_IN_MM_PER_PS;
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_VARIANCE]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->rtt_sd =
                sqrt(nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_VARIANCE]));
    }
    if (tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_SPREAD]) {
        // TODO(b/263231258): Differentiate whether the value was given.
        rttResult->rtt_spread =
                nla_get_u64(tb[NL80211_PMSR_FTM_RESP_ATTR_RTT_SPREAD]);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_LCI]) {
        int len = nla_len(tb[NL80211_PMSR_FTM_RESP_ATTR_LCI]);
        int size = sizeof(wifi_information_element) + len;
        rttResult->LCI = reinterpret_cast<wifi_information_element*>(
                ::operator new(size));
        rttResult->LCI->id = 0; // Note: ID value is undefined and unused.
        rttResult->LCI->len = len;
        memcpy(rttResult->LCI->data,
               nla_data(tb[NL80211_PMSR_FTM_RESP_ATTR_LCI]), len);
    }

    if (tb[NL80211_PMSR_FTM_RESP_ATTR_CIVICLOC]) {
        int len = nla_len(tb[NL80211_PMSR_FTM_RESP_ATTR_CIVICLOC]);
        int size = sizeof(wifi_information_element) + len;
        rttResult->LCR = reinterpret_cast<wifi_information_element*>(
                ::operator new(size));
        rttResult->LCR->id = 0; // Note: ID value is undefined and unused.
        rttResult->LCR->len = len;
        memcpy(rttResult->LCR->data,
               nla_data(tb[NL80211_PMSR_FTM_RESP_ATTR_CIVICLOC]), len);
    }

    return WIFI_SUCCESS;
}

static wifi_error parsePmsrResp(nlattr* resp, wifi_rtt_result* rttResult) {
    nlattr* tb[NL80211_PMSR_RESP_ATTR_MAX + 1];
    nlattr* pmsr;
    int err = nla_parse_nested(tb, NL80211_PMSR_RESP_ATTR_MAX, resp,
                               PMSR_RESP_POLICY);
    if (err) {
        return WIFI_ERROR_INVALID_ARGS;
    }

    // TODO(b/263231258): Support NL80211_PMSR_RESP_ATTR_AP_TSF

    if (tb[NL80211_PMSR_RESP_ATTR_STATUS]) {
        rttResult->status = convertPmsrStatusToWifiRttStatus(
                static_cast<nl80211_peer_measurement_status>(
                        nla_get_u32(tb[NL80211_PMSR_RESP_ATTR_STATUS])));
    }

    if (tb[NL80211_PMSR_RESP_ATTR_HOST_TIME]) {
        rttResult->ts = nla_get_u64(tb[NL80211_PMSR_RESP_ATTR_HOST_TIME]);
    }

    if (tb[NL80211_PMSR_RESP_ATTR_DATA]) {
        int rem;
        wifi_error ret;
        nla_for_each_nested(pmsr, tb[NL80211_PMSR_RESP_ATTR_DATA], rem) {
            switch (nla_type(pmsr)) {
                case NL80211_PMSR_TYPE_FTM:
                    ret = parseFtmResult(pmsr, rttResult);
                    if (ret) {
                        return ret;
                    }
                    break;
                default: return WIFI_ERROR_UNKNOWN;
            }
        }
    }

    return WIFI_SUCCESS;
}

static wifi_error
parsePmsrPeerResult(nlattr* peer, wifi_rtt_result* rttResult) {
    if (!peer) {
        return WIFI_ERROR_INVALID_ARGS;
    }

    nlattr* tb[NL80211_PMSR_PEER_ATTR_MAX + 1];

    int err = nla_parse_nested(tb, NL80211_PMSR_PEER_ATTR_MAX, peer,
                               PMSR_PEER_RESULT_POLICY);
    if (err) {
        return WIFI_ERROR_INVALID_ARGS;
    }

    if (tb[NL80211_PMSR_PEER_ATTR_ADDR]) {
        memcpy(rttResult->addr, nla_data(tb[NL80211_PMSR_PEER_ATTR_ADDR]),
               ETH_ALEN);
    }

    if (tb[NL80211_PMSR_PEER_ATTR_RESP]) {
        wifi_error ret =
                parsePmsrResp(tb[NL80211_PMSR_PEER_ATTR_RESP], rttResult);
        if (ret) {
            return ret;
        }
    }

    return WIFI_SUCCESS;
};

wifi_error parsePmsrResults(nlattr* result, RttResult* rttResults) {
    int rem;
    nlattr* peers;
    nlattr* peer;

    if (!rttResults || rttResults->mResults.size() != 0) {
        ALOGE("Internal error: Expect non-null empty rttResult");
        return WIFI_ERROR_INVALID_ARGS;
    }

    peers = nla_find(reinterpret_cast<nlattr*>(nla_data(result)),
                     nla_len(result), NL80211_PMSR_ATTR_PEERS);
    if (!peers) {
        return WIFI_ERROR_UNKNOWN;
    }

    int count = 0;
    nla_for_each_nested(peer, peers, rem) {
        count++;
    }

    rttResults->mResults.reserve(count);

    nla_for_each_nested(peer, peers, rem) {
        auto rttResult = rttResults->mResults.emplace_back();

        // For any non-empty fields will be 0.
        memset(&rttResult, 0, sizeof(rttResult));
        wifi_error ret = parsePmsrPeerResult(peer, &rttResult);
        if (ret) {
            return ret;
        }
    }

    return WIFI_SUCCESS;
}

wifi_error buildPmsrCapabilitiesRequest(const int deviceIndex, const int family,
                                        nl_msg* request) {
    if (!genlmsg_put(request, NL_AUTO_PORT, NL_AUTO_SEQ, family, 0,
                     NLM_F_REQUEST, NL80211_CMD_GET_WIPHY, 0)) {
        return WIFI_ERROR_UNKNOWN;
    }

    if (nla_put_u32(request, NL80211_ATTR_WIPHY, deviceIndex)) {
        return WIFI_ERROR_OUT_OF_MEMORY;
    }

    return WIFI_SUCCESS;
}

static wifi_error parseFtmCapa(nlattr* ftm, // attr[NL80211_PMSR_ATTR_TYPE_CAPA]
                               wifi_rtt_capabilities* capabilities) {
    nlattr* tb[NL80211_PMSR_FTM_CAPA_ATTR_MAX + 1];
    int ret = nla_parse_nested(tb, NL80211_PMSR_FTM_CAPA_ATTR_MAX, ftm,
                               FTM_CAPA_POLICY);
    if (ret) {
        return WIFI_ERROR_NOT_SUPPORTED;
    }
    if (tb[NL80211_PMSR_FTM_CAPA_ATTR_PREAMBLES]) {
        capabilities->preamble_support = convertToWifiRttPreamblesSupport(
                nla_get_u32(tb[NL80211_PMSR_FTM_CAPA_ATTR_PREAMBLES]));
    }
    if (tb[NL80211_PMSR_FTM_CAPA_ATTR_BANDWIDTHS]) {
        capabilities->bw_support = convertToWifiRttBandwidthsSupport(
                nla_get_u32(tb[NL80211_PMSR_FTM_CAPA_ATTR_BANDWIDTHS]));
    }
    capabilities->lci_support = !!tb[NL80211_PMSR_FTM_CAPA_ATTR_REQ_LCI];
    capabilities->lcr_support = !!tb[NL80211_PMSR_FTM_CAPA_ATTR_REQ_CIVICLOC];

    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_TRIGGER_BASED
    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_NON_TRIGGER_BASED
    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_ASAP
    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_NON_ASAP
    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_MAX_FTMS_PER_BURST
    // TODO(b/263231258): Handle NL80211_PMSR_FTM_CAPA_ATTR_MAX_BURSTS_EXPONENT

    // TODO(b/237447736): Fill responder_supported by reading ext_features
    //                    NL80211_EXT_FEATURE_ENABLE_FTM_RESPONDER
    capabilities->responder_supported = false;

    capabilities->rtt_ftm_supported = true;
    // TODO(b/263231083): Upstream rtt_one_sided_supported
    capabilities->rtt_one_sided_supported = true;
    // TODO(b/263231083): Upstream mc_version or ignore.
    //                    Value doesn't seem to be referenced other than dump.
    capabilities->mc_version = 40;
    return WIFI_SUCCESS;
}

wifi_error
parsePmsrCapabilities(nlattr* pmsr, wifi_rtt_capabilities* capabilities) {
    if (!pmsr || !capabilities) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    memset(capabilities, 0, sizeof(wifi_rtt_capabilities));

    nlattr* tb[NL80211_PMSR_ATTR_MAX + 1];
    int ret =
            nla_parse_nested(tb, NL80211_PMSR_ATTR_MAX, pmsr, PMSR_CAPA_POLICY);
    wifi_error err = WIFI_SUCCESS;
    if (ret) {
        err = WIFI_ERROR_NOT_SUPPORTED;
        goto end;
    }

    // TODO(b/263231258): Supports NL80211_PMSR_ATTR_MAX_PEERS
    //                    and limit num_rtt_config with it.
    // TODO(b/263231258): Support NL80211_PMSR_ATTR_RANDOMIZE_MAC_ADDR
    if (!tb[NL80211_PMSR_ATTR_TYPE_CAPA]) {
        err = WIFI_ERROR_NOT_SUPPORTED;
        goto end;
    }

    int size;
    nlattr* nla;
    nla_for_each_nested(nla, tb[NL80211_PMSR_ATTR_TYPE_CAPA], size) {
        int type = nla_type(nla);
        switch (type) {
            case NL80211_PMSR_TYPE_FTM:
                err = parseFtmCapa(nla, capabilities);
                if (err) {
                    goto end;
                }
                break;
            default: ALOGI("Unknown PMSR, type=%d", type);
        }
    }

end:
    if (err) {
        capabilities->rtt_ftm_supported = false;
    }
    return err;
}

} // namespace utils
} // namespace pmsr