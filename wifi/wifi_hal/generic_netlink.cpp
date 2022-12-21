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

#include "generic_netlink.h"

#include "generic_netlinkmessage.h"
#include "log.h"

#include <asm-generic/errno-base.h>
#include <asm-generic/errno.h>
#include <cerrno>
#include <errno.h>
#include <hardware_legacy/wifi_hal.h>
#include <linux/netlink.h>
#include <linux/nl80211.h>
#include <netlink-private/types.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/genl.h>
#include <netlink/netlink.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// Static callbacks

static int error_handler(sockaddr_nl* /*nla*/, nlmsgerr* err, void* arg) {
    wifi_error* ret = (wifi_error*)arg;
    ALOGE("Error from kernel, errno=%d, msg=%s", err->error,
          strerror((err->error)));
    switch (-err->error) {
        case EOPNOTSUPP: // the same with ENOTSUP
        case ENOSYS: *ret = WIFI_ERROR_NOT_SUPPORTED; break;
        case ENOBUFS:
        case ENOMEM: *ret = WIFI_ERROR_OUT_OF_MEMORY; break;
        case EINVAL: *ret = WIFI_ERROR_INVALID_ARGS; break;
        case EALREADY:
        case EINPROGRESS: *ret = WIFI_ERROR_TOO_MANY_REQUESTS; break;
        case EBUSY: *ret = WIFI_ERROR_BUSY; break;
        default: *ret = WIFI_ERROR_UNKNOWN;
    }
    return NL_STOP;
}

static int finish_handler(nl_msg* /*msg*/, void* arg) {
    wifi_error* ret = reinterpret_cast<wifi_error*>(arg);
    *ret = WIFI_SUCCESS;
    return NL_SKIP;
}

static int ack_handler(nl_msg* /*msg*/, void* arg) {
    wifi_error* ret = reinterpret_cast<wifi_error*>(arg);
    *ret = WIFI_SUCCESS;
    return NL_STOP;
}

static int valid_handler(nl_msg* msg, void* arg) {
    genlmsghdr* gnlh = utils::getHeader(msg);
    if (!gnlh) {
        // Shouldn't be happen, but just in case.
        ALOGE("Ignoring reply with invalid header");
        return NL_STOP;
    }
    nl80211_commands cmd = static_cast<nl80211_commands>(gnlh->cmd);
    GenericNetlink* netlink = reinterpret_cast<GenericNetlink*>(arg);
    GenericNetlink::ReplyHandler replyHandler =
            netlink->popPendingReplyHandler(cmd);

    if (replyHandler) {
        GenericNetlinkMessage message(msg);
        replyHandler(message);
    } else {
        ALOGW("Ignoring unexpected reply, nl80211_commands=%d", cmd);
    }

    return NL_OK;
}

// GenericNetlink definitions

GenericNetlink::GenericNetlink() : mSocket(nullptr) {
}

GenericNetlink::~GenericNetlink() {
    if (mSocket) {
        nl_socket_free(mSocket);
        mSocket = nullptr;
    }
}

bool GenericNetlink::init() {
    if (mSocket) {
        ALOGE("Generic GenericNetlink already initialized");
        return false;
    }

    mSocket = nl_socket_alloc();
    if (!mSocket) {
        ALOGE("Could not allocate nl_sock");
        return false;
    }
    nl_socket_disable_auto_ack(mSocket);

    int ret = genl_connect(mSocket);
    if (!ret) {
        ALOGE("Failed to connect to NETLINK_GENERIC: %s (ret=%d)",
              nl_geterror(ret), ret);
        return false;
    }

    ret = nl_socket_set_buffer_size(mSocket, 8192, 8192);
    if (ret < 0) {
        ALOGE("Failed to set socket buffer size: %s (ret=%d)", nl_geterror(ret),
              ret);
        return false;
    }

    // Picked more general name NL80211_GENL_NAME ('nl80211')
    // instead of 'MAC80211_HWSIM'.
    mFamily = genl_ctrl_resolve(mSocket, NL80211_GENL_NAME);

    return true;
}

wifi_error
GenericNetlink::sendMessage(wifi_request_id id, GenericNetlinkMessage& message,
                            ReplyHandler handler) {
    if (message.getExpectedReplyCmd() == NL80211_CMD_UNSPEC) {
        ALOGE("Internal bug: oneway call isn't supported yet");
        return WIFI_ERROR_INVALID_ARGS;
    }

    // Keep lock the entire time so that we can safely erase the handler
    // without worrying about another call to sendAsync adding a handler that
    // shouldn't be deleted.
    std::unique_lock<std::mutex> lock(mHandlersMutex);
    // Register handler before sending in case the read thread picks up the
    // response between the send thread sending and registering the handler.

    nl80211_commands cmd = message.getCmd();
    for (auto& pendingReplyHandler : mPendingReplyHandlers) {
        if (pendingReplyHandler.mCmd == cmd) {
            // Currently disallows the same calls to be handled simulataneoulsy.
            // See comments in interface.cpp for all GenericNetlink usages.
            return WIFI_ERROR_TOO_MANY_REQUESTS;
        }
    }
    mPendingReplyHandlers.emplace_back(id, cmd, message.getExpectedReplyCmd(),
                                       std::move(handler));

    // Note: This call may modify given message.
    int err = nl_send_auto(mSocket, message.getNlMessage());
    if (err < 0) {
        ALOGE("Failed to send generic netlink message: %s", strerror(err));
        return WIFI_ERROR_UNKNOWN;
    }
    return WIFI_SUCCESS;
}

wifi_error
GenericNetlink::removePendingReplyHandler(const wifi_request_id id,
                                          const nl80211_commands cmd) {
    std::unique_lock<std::mutex> lock(mHandlersMutex);

    for (auto pendingReplyHandler = mPendingReplyHandlers.begin();
         pendingReplyHandler != mPendingReplyHandlers.end();
         pendingReplyHandler++) {
        if (pendingReplyHandler->mCmd == cmd) {
            if (pendingReplyHandler->mId == id) {
                mPendingReplyHandlers.erase(pendingReplyHandler);
                return WIFI_SUCCESS;
            }
            return WIFI_ERROR_INVALID_REQUEST_ID;
        }
    }
    return WIFI_ERROR_INVALID_ARGS;
}

GenericNetlink::ReplyHandler
GenericNetlink::popPendingReplyHandler(const nl80211_commands expectedReplyCmd) {
    std::unique_lock<std::mutex> lock(mHandlersMutex);
    for (auto pendingReplyHandler = mPendingReplyHandlers.begin();
         pendingReplyHandler != mPendingReplyHandlers.end();
         pendingReplyHandler++) {
        if (pendingReplyHandler->mExpectedReplyCmd == expectedReplyCmd) {
            auto handler = mPendingReplyHandlers.erase(pendingReplyHandler);
            return std::move(handler->mHandler);
        }
    }
    return nullptr;
}

wifi_error GenericNetlink::readMessage() {
    // Initial value shouldn't be used anywhere else.
    wifi_error err = static_cast<wifi_error>(1);

    nl_cb* cb = nl_cb_alloc(NL_CB_DEFAULT);

    nl_cb_err(cb, NL_CB_CUSTOM, error_handler, &err);
    nl_cb_set(cb, NL_CB_FINISH, NL_CB_CUSTOM, finish_handler, &err);
    nl_cb_set(cb, NL_CB_ACK, NL_CB_CUSTOM, ack_handler, &err);
    nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, valid_handler, this);

    while (err > 0) {
        nl_recvmsgs(mSocket, cb);
    }

    nl_cb_put(cb);

    if (err) {
        ALOGE("Failed to read message from GenericNetlink, err=%d", err);
    }

    return err;
}
