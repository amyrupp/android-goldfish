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

#pragma once

#include <android-base/macros.h>
#include <functional>
#include <hardware_legacy/rtt.h>
#include <hardware_legacy/wifi_hal.h>
#include <linux/nl80211.h>
#include <list>
#include <memory>
#include <mutex>
#include <netlink/socket.h>
#include <stdint.h>

#include "generic_netlinkmessage.h"

class GenericNetlink {
public:
    using ReplyHandler = std::function<void(GenericNetlinkMessage&)>;
    using StopHandler = std::function<void()>;
    GenericNetlink();
    ~GenericNetlink();

    bool init();
    void stop(StopHandler stopHandler);

    wifi_error sendMessage(const wifi_request_id id,
                           GenericNetlinkMessage& message,
                           ReplyHandler handler);

    wifi_error sendMessage(GenericNetlinkMessage& message,
                           ReplyHandler handler) {
        return sendMessage(0, message, handler);
    }

    wifi_error removePendingReplyHandler(const wifi_request_id id,
                                         const nl80211_commands cmd);

    wifi_error removePendingReplyHandler(const nl80211_commands cmd) {
        return removePendingReplyHandler(0, cmd);
    }

    ReplyHandler popPendingReplyHandler(
            const nl80211_commands expectedReplyCmd);

    wifi_error readMessage();

    int getSocket() const { return mSocket->s_fd; }
    int getFamily() const { return mFamily; }

private:
    struct PendingReplyHandler {
        PendingReplyHandler(const wifi_request_id id,
                            const nl80211_commands cmd,
                            const nl80211_commands expectedReplyCmd,
                            ReplyHandler handler)
            : mId(id),
              mCmd(cmd),
              mExpectedReplyCmd(expectedReplyCmd),
              mHandler(std::move(handler)) {
        }

        const wifi_request_id mId;
        const nl80211_commands mCmd;
        const nl80211_commands mExpectedReplyCmd;
        ReplyHandler mHandler;
    };

    nl_sock* mSocket;
    int mFamily;

    std::list<PendingReplyHandler> mPendingReplyHandlers;
    std::mutex mHandlersMutex;
    std::mutex mStopHandlerMutex;
    StopHandler mStopHandler;

    DISALLOW_COPY_AND_ASSIGN(GenericNetlink);
};
