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

#include <functional>
#include <mutex>
#include <stdint.h>
#include <vector>
#include <linux/nl80211.h>
#include <hardware_legacy/wifi_hal.h>
#include <hardware_legacy/rtt.h>
#include <netlink/socket.h>
#include <memory>

#include "generic_netlinkmessage.h"

class GenericNetlink {
public:
    using ReplyHandler = std::function<void (const GenericNetlinkMessage&)>;
    using StopHandler = std::function<void ()>;
    GenericNetlink();
    ~GenericNetlink();

    bool init();
    void stop(StopHandler stopHandler);

    wifi_error sendMessage(const wifi_request_id id,
                           std::unique_ptr<GenericNetlinkMessage> message,
                           ReplyHandler handler);

    wifi_error sendMessage(std::unique_ptr<GenericNetlinkMessage> message,
                           ReplyHandler handler) {
        return sendMessage(0 /* unused */, std::move(message), handler);
    }

    wifi_error removePendingReplyHandler(const wifi_request_id id,
                                         const enum nl80211_commands cmd);

    wifi_error removePendingReplyHandler(const enum nl80211_commands cmd) {
        return removePendingReplyHandler(0, cmd);
    }

    wifi_error handleEvent();

    int getSocket() const;

private:
    class PendingReplyHandler {
    public:
        PendingReplyHandler(const wifi_request_id id,
                            const enum nl80211_commands cmd,
                            const enum nl80211_commands expectedReplyCmd,
                            const ReplyHandler handler)
            : mId(id),
              mCmd(cmd),
              ExpectedReplyCmd(expectedReplyCmd),
              mHandler(handler) { }

        const wifi_request_id mId;
        const enum nl80211_commands mCmd;
        const enum nl80211_commands ExpectedReplyCmd;
        const ReplyHandler mHandler;
    };

    struct nl_sock *mSocket;

    GenericNetlink(const GenericNetlink&) = delete;
    GenericNetlink& operator=(const GenericNetlink&) = delete;

    std::vector<PendingReplyHandler> mPendingReplyHandlers;
    std::mutex mHandlersMutex;
    std::mutex mStopHandlerMutex;
    StopHandler mStopHandler;
};
