/*
 * Copyright (C) 2017 The Android Open Source Project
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

#include "info.h"

#include "log.h"
#include "utils.h"

#include <poll.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

static const char* const kInterfaceNames[] = {"wlan0", "wlan1"};

static const size_t kControlRead = 0;
static const size_t kControlWrite = 1;

enum EventFd {
    NetlinkFd,
    ControlFd,
    MaxEventFd,
};

Info::Info() {
    mInterfaces.reserve(sizeof(kInterfaceNames) / sizeof(kInterfaceNames[0]));
    mInterfaceHandles.reserve(sizeof(kInterfaceNames) / sizeof(kInterfaceNames[0]));
    for (const auto& name : kInterfaceNames) {
        std::string test_path = std::string("/sys/class/net/") + name;
        struct stat ignored_statbuf;
        if (stat(test_path.c_str(), &ignored_statbuf) == 0) {
            mInterfaces.emplace_back(mNetlink, name);
            auto handle = reinterpret_cast<wifi_interface_handle>(&mInterfaces.back());
            mInterfaceHandles.emplace_back(handle);
        }
    }

    mControlPipe[kControlRead] = -1;
    mControlPipe[kControlWrite] = -1;
}

Info::~Info() {
    utils::closeIfOpen(&mControlPipe[kControlRead]);
    utils::closeIfOpen(&mControlPipe[kControlWrite]);
}

bool Info::init() {
    if (!mNetlink.init()) {
        return false;
    }
    for (auto& iface : mInterfaces) {
        if (!iface.init()) {
            return false;
        }
    }
    int status = ::pipe2(mControlPipe, O_CLOEXEC);
    if (status != 0) {
        ALOGE("Failed to create control pipe: %s", strerror(errno));
        return false;
    }
    return true;
}

bool Info::eventLoop() {
    struct pollfd fds[MaxEventFd];
    memset(fds, 0, sizeof(fds));
    fds[NetlinkFd].fd = mNetlink.getSocket();
    fds[NetlinkFd].events = POLLIN;
    fds[ControlFd].fd = mControlPipe[kControlRead];
    fds[ControlFd].events = POLLIN;

    for (;;) {
        int status = ::poll(fds, MaxEventFd, -1);
        if (status == 0) {
            // Timeout, not really supposed to happen
            ALOGW("poll encountered a timeout despite infinite timeout");
            continue;
        } else if (status < 0) {
            if (errno == EINTR) {
                continue;
            }
            ALOGE("poll encountered an error: %s", strerror(errno));
            return false;
        }
        if (fds[NetlinkFd].revents & POLLIN) {
            mNetlink.readMessage(fds[NetlinkFd].fd);
        }
        if (fds[ControlFd].revents & POLLIN) {
            if (readControlMessage()) {
                // Make a copy of the stop handler while holding the lock
                // and then call it after releasing the lock. This prevents
                // the potential deadlock of someone calling stop from the
                // stop callback. The drawback of this is that if someone
                // calls stop again with a new stop handler that new stop
                // handler might not be called if the timing is wrong.
                // Both of these scenarios indicate highly questionable
                // behavior on the callers part but at least this way the
                // event loop will terminate which seems better than a
                // total deadlock.
                StopHandler handler;
                {
                    std::unique_lock<std::mutex> lock(mStopHandlerMutex);
                    handler = mStopHandler;
                }
                if (handler) {
                    handler();
                }
                return true;
            }
        }
    }
}

bool Info::readControlMessage() {
    char buffer[32];

    for (;;) {
        int bytesReceived =
                ::recv(mControlPipe[kControlRead], buffer, sizeof(buffer), 0);
        if (bytesReceived < 0) {
            if (errno == EINTR) {
                continue;
            }
        } else if (bytesReceived == 0) {
            return false;
        }
        return true;
    }
}

void Info::stop(StopHandler stopHandler) {
    char stop = 1;
    // Set the handler before writing so that it's guaranteed to be available
    // when the event loop reads from the control pipe.
    {
        // No need to keep the lock while writing so make it scoped
        std::unique_lock<std::mutex> lock(mStopHandlerMutex);
        mStopHandler = stopHandler;
    }
    ::write(mControlPipe[kControlWrite], &stop, sizeof(stop));
}

wifi_error Info::getInterfaces(int* num, wifi_interface_handle** interfaces) {
    if (num == nullptr || interfaces == nullptr) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *num = mInterfaceHandles.size();
    *interfaces = mInterfaceHandles.data();

    return WIFI_SUCCESS;
}

