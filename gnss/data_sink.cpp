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

#include "data_sink.h"

#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))

namespace goldfish {

void DataSink::gnssLocation(const ahg20::GnssLocation& loc) const {
    std::unique_lock<std::mutex> lock(mtx);
    if (cb20) {
        cb20->gnssLocationCb_2_0(loc);
    }
    if (cb11) {
        cb11->gnssLocationCb(loc.v1_0);
    }
    if (cb10) {
        cb10->gnssLocationCb(loc.v1_0);
    }
}

void DataSink::gnssSvStatus(const hidl_vec<ahg20::IGnssCallback::GnssSvInfo>& svInfoList20) const {
    std::unique_lock<std::mutex> lock(mtx);
    if (cb20) {
        cb20->gnssSvStatusCb_2_0(svInfoList20);
    }

    if (cb11 || cb10) {
        ahg10::IGnssCallback::GnssSvStatus gnssSvStatus10;
        int i = 0;
        for (const auto& sv: svInfoList20) {
            gnssSvStatus10.gnssSvList[i] = sv.v1_0;
            ++i;
            if (i == ARRAY_SIZE(gnssSvStatus10.gnssSvList)) {
                break;
            }
        }
        gnssSvStatus10.numSvs = i;

        if (cb11) {
            cb11->gnssSvStatusCb(gnssSvStatus10);
        }
        if (cb10) {
            cb10->gnssSvStatusCb(gnssSvStatus10);
        }
    }
}

void DataSink::gnssStatus(const ahg10::IGnssCallback::GnssStatusValue status) const {
    std::unique_lock<std::mutex> lock(mtx);
    if (cb20) {
        cb20->gnssStatusCb(status);
    }
    if (cb11) {
        cb11->gnssStatusCb(status);
    }
    if (cb10) {
        cb10->gnssStatusCb(status);
    }
}

void DataSink::gnssNmea(const ahg10::GnssUtcTime ts,
                        const hidl_string& nmea) const {
    std::unique_lock<std::mutex> lock(mtx);
    if (cb20) {
        cb20->gnssNmeaCb(ts, nmea);
    }
    if (cb11) {
        cb11->gnssNmeaCb(ts, nmea);
    }
    if (cb10) {
        cb10->gnssNmeaCb(ts, nmea);
    }
}

void DataSink::setCallback20(sp<ahg20::IGnssCallback> cb) {
    std::unique_lock<std::mutex> lock(mtx);
    cb20 = std::move(cb);
}

void DataSink::setCallback11(sp<ahg11::IGnssCallback> cb) {
    std::unique_lock<std::mutex> lock(mtx);
    cb11 = std::move(cb);
}

void DataSink::setCallback10(sp<ahg10::IGnssCallback> cb) {
    std::unique_lock<std::mutex> lock(mtx);
    cb10 = std::move(cb);
}

void DataSink::cleanup() {
    std::unique_lock<std::mutex> lock(mtx);
    cb20 = nullptr;
    cb11 = nullptr;
    cb10 = nullptr;
}

}  // namespace goldfish
