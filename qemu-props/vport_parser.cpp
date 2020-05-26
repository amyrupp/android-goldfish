/*
 * Copyright (C) 2020 The Android Open Source Project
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

/* this program is used to read a set of system properties and their values
 * from the emulator program and set them in the currently-running emulated
 * system. It does so by connecting to the 'boot-properties' qemud service.
 *
 * This file parses the sys/class/virtio-ports/<id>/name
 * and set up qemu.vport.modem.serial=/dev/<id> so that reference-ril
 * can open it later
 */

#define LOG_TAG  "qemu-props"

#include <fstream>
#include <string>
#include <android-base/strings.h>
#include <log/log.h>
#include <cutils/properties.h>

#include<unistd.h>
#include<dirent.h>
#include<error.h>
#include<string.h>

static void set_port_prop(const char* filename, const char* portname) {
    std::string line;
    std::ifstream myfile(filename);
    std::string portdev = std::string{"/dev/"} + portname;
    if (myfile.is_open()) {
        while (std::getline(myfile, line)) {
            std::string serialname = android::base::Trim(line);
            if (serialname.empty()) {
                continue;
            }
            serialname = std::string("qemu.vport.") + serialname;
            if(property_set(serialname.c_str(), portdev.c_str()) < 0) {
                ALOGW("could not set property 'qemu.%s' to '%s'", serialname.c_str(), portdev.c_str());
            } else {
                ALOGI("successfully set property '%s' to '%s'", serialname.c_str(), portdev.c_str());
            }
        }
        myfile.close();
    }
}

static void read_virio_ports_dir(const char *cpath)
{
    std::string path(cpath);
    DIR *dp;
    if((dp=opendir(path.c_str()))==NULL) {
        ALOGW("cannot open dir %s; %s\n", cpath, strerror(errno));
        return;
    }
    struct dirent *files;
    while((files=readdir(dp))!=NULL)
    {
        if( std::string(files->d_name) == std::string(".") ||
                std::string(files->d_name) == std::string("..")) {
            continue;
        }

        std::string filename = path + std::string("/") + std::string(files->d_name) + "/name";
        set_port_prop(filename.c_str(), files->d_name);
    }
    closedir(dp);
}

void parse_virtio_serial() {
    read_virio_ports_dir("/sys/class/virtio-ports");
}



