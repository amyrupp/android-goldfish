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

namespace utils {

void closeIfOpen(int* fd) {
    if (*fd != -1) {
        ::close(*fd);
        *fd = -1;
    }
}

int lookupDeviceIndex(const char *interfaceName) {
    char buf[100];
    snprintf(buf, sizeof(buf), "/sys/class/net/%s/dev_id", interfaceName);

    int fd = open(buf, O_RDONLY);
    if (fd < 0) {
        return -1;
    }
    int pos = read(fd, buf, sizeof(buf) - 1);
    if (pos < 0) {
        close(fd);
        return -1;
    }
    buf[pos] = '\0';
    close(fd);

    errno = 0;
    int index = strtol(buf, NULL, 16);
    if (errno != 0) {
        return -1;
    }
    return index;
}

}  // namespace utils