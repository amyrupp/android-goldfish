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

#pragma once

#include "result.h"

#include <string>

struct nl_sock;
struct nl_msg;
class RouteNetlinkMessage;
class IpLink {
public:
    IpLink(){};
    ~IpLink();
    Result init();
    Result activateInterface(std::string ifName);
    Result setNamespace(std::string ifName, int nsPid);
    Result createVirtualEthernet(std::string ifName,
                                 std::string peerIfName,
                                 int nsPid);

private:
    Result vethSetPeerAttrs(RouteNetlinkMessage& msg,
                            std::string peerIfName,
                            int nsPid);
    Result sendAndWaitForAck(struct nl_sock* sk, RouteNetlinkMessage& msg);
    struct nl_sock* mSocket;
    static const int kNetlinkFamily;
};