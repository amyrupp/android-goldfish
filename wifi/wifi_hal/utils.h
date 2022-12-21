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

#include <android-base/file.h>
#include <android-base/parseint.h>
#include <android-base/stringprintf.h>
#include <errno.h>
#include <netlink/genl/genl.h>
#include <netlink/msg.h>

#include "log.h"

namespace utils {

inline struct genlmsghdr* getHeader(struct nl_msg* msg) {
    return genlmsg_hdr(nlmsg_hdr(msg));
}

inline void closeIfOpen(int* fd) {
    if (*fd != -1) {
        ::close(*fd);
        *fd = -1;
    }
}

inline int lookupDeviceIndex(const char* interfaceName) {
    // Path format is "/sys/class/net/${interfaceName}/dev_id"
    std::string path = android::base::StringPrintf("/sys/class/net/%s/dev_id",
                                                   interfaceName);
    std::string content;
    android::base::ReadFileToString(path, &content);

    int devId;
    bool ret = android::base::ParseInt(content, &devId);
    if (!ret) {
        ALOGE("Failed to retrieve network deviceId, path=%s, value=%s",
              path.c_str(), content.c_str());
        return -1;
    }
    return devId;
}

} // namespace utils