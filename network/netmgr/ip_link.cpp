/*
 * Copyright 2019, The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "ip_link.h"

#include "log.h"

#include <errno.h>
#include <linux/veth.h>
#include <net/if.h>
#include <netlink/msg.h>
#include <netlink/netlink.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

class RouteNetlinkMessage {
public:
    class NestedAttributeHelper {
    public:
        NestedAttributeHelper(struct nl_msg* msg, int attrType)
            : mMsg(msg), mAttr(nla_nest_start(msg, attrType)) {}
        ~NestedAttributeHelper() { nla_nest_end(mMsg, mAttr); }
        struct nl_msg* mMsg;
        struct nlattr* mAttr;
    };

    RouteNetlinkMessage() : mMessage(nullptr) {}
    ~RouteNetlinkMessage() {
        if (mMessage) {
            nlmsg_free(mMessage);
        }
    }
    Result init(int cmd, int flags) {
        if (mMessage) {
            return Result::error("Message has already been initialized.");
        }
        mMessage = nlmsg_alloc_simple(cmd, flags);
        if (!mMessage) {
            return Result::error(
                    "Unable to allocate message with cmd %d and flags %d", cmd,
                    flags);
        }
        return Result::success();
    }

    Result addIfInfoMsg(int devIndex, unsigned int flags) {
        struct ifinfomsg ifi = {
                .ifi_family = AF_UNSPEC,
                .ifi_index = devIndex,
                .ifi_flags = flags,
        };
        if (nlmsg_append(mMessage, &ifi, sizeof(ifi), NLMSG_ALIGNTO) < 0) {
            return Result::error("Unable to append message");
        } else {
            return Result::success();
        }
    }

    struct nl_msg* get() {
        return mMessage;
    }

private:
    struct nl_msg* mMessage;
};

const int IpLink::kNetlinkFamily = NETLINK_ROUTE;

IpLink::~IpLink() {
    if (mSocket) {
        nl_socket_free(mSocket);
    }
}

Result IpLink::init() {
    mSocket = nl_socket_alloc();
    if (!mSocket) {
        return Result::error("Failed to allocate netlink socket");
    }
    int status = nl_connect(mSocket, kNetlinkFamily);
    if (status < 0) {
        return Result::error("Socket connect family NETLINK_ROUTE failed: %d",
                             status);
    }
    return Result::success();
}

Result IpLink::activateInterface(std::string ifName) {
    const char* name = ifName.c_str();
    int index = if_nametoindex(name);
    if (index == 0) {
        return Result::error("%s: Unable to get %s device index", __FUNCTION__,
                             name);
    }
    RouteNetlinkMessage msg;
    Result res = msg.init(RTM_NEWLINK, NLM_F_REQUEST);
    if (!res) {
        return res;
    }
    res = msg.addIfInfoMsg(index, IFF_UP | IFF_RUNNING);
    if (!res) {
        return res;
    }
    return sendAndWaitForAck(mSocket, msg);
}

Result IpLink::setNamespace(std::string ifName, int nsPid) {
    const char* name = ifName.c_str();
    int index = if_nametoindex(name);
    if (index == 0) {
        return Result::error("%s: Unable to get %s interface index",
                             __FUNCTION__, name);
    }

    RouteNetlinkMessage msg;
    Result res = msg.init(RTM_NEWLINK, NLM_F_REQUEST);
    if (!res) {
        return res;
    }
    res = msg.addIfInfoMsg(index, 0);
    if (!res) {
        return res;
    }
    if (nla_put(msg.get(), IFLA_NET_NS_PID, sizeof(nsPid), &nsPid) < 0) {
        return Result::error("%s Unable to set namespace pid to %d ",
                             __FUNCTION__, nsPid);
    }

    return sendAndWaitForAck(mSocket, msg);
}

Result IpLink::createVirtualEthernet(std::string ifName,
                                     std::string peerIfName,
                                     int nsPid) {
    RouteNetlinkMessage msg;
    Result res = msg.init(RTM_NEWLINK, NLM_F_CREATE | NLM_F_EXCL);
    if (!res) {
        return res;
    }
    res = msg.addIfInfoMsg(0, 0);
    if (!res) {
        return res;
    }

    if (nla_put(msg.get(), IFLA_IFNAME, ifName.size(), ifName.c_str()) < 0) {
        return Result::error("%s Unable to set interface name to %s",
                             __FUNCTION__, ifName.c_str());
    }

    {
        RouteNetlinkMessage::NestedAttributeHelper helper(msg.get(),
                                                          IFLA_LINKINFO);
        if (nla_put(msg.get(), IFLA_INFO_KIND, sizeof("veth"), "veth") < 0) {
            return Result::error("Unable to set type to veth");
        }
        res = vethSetPeerAttrs(msg, peerIfName, nsPid);
        if (!res) {
            return res;
        }
    }

    return sendAndWaitForAck(mSocket, msg);
}

Result IpLink::sendAndWaitForAck(struct nl_sock* sk, RouteNetlinkMessage& msg) {
    int err;
    err = nl_send_auto(sk, msg.get());
    if (err < 0) {
        return Result::error("Failed to send on netlink socket");
    }
    err = nl_wait_for_ack(sk);
    if (err < 0) {
        return Result::error("Failed to ack");
    }
    return Result::success();
}

Result IpLink::vethSetPeerAttrs(RouteNetlinkMessage& msg,
                                std::string peerIfName,
                                int nsPid) {
    {
        RouteNetlinkMessage::NestedAttributeHelper helper(msg.get(),
                                                          IFLA_INFO_DATA);
        {
            RouteNetlinkMessage::NestedAttributeHelper helper(msg.get(),
                                                              VETH_INFO_PEER);
            Result res = msg.addIfInfoMsg(0, 0);
            if (!res) {
                return res;
            }
            if (nla_put(msg.get(), IFLA_IFNAME, peerIfName.size(),
                        peerIfName.c_str()) < 0) {
                return Result::error("Unable to set name to %s",
                                     peerIfName.c_str());
            }
            if (nla_put(msg.get(), IFLA_NET_NS_PID, sizeof(nsPid), &nsPid) <
                0) {
                return Result::error("Unable to set namespace pid to %d",
                                     nsPid);
            }
        }
    }
    return Result::success();
}