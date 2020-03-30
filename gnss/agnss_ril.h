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

#pragma once
#include <android/hardware/gnss/2.0/IAGnssRil.h>

namespace goldfish {
namespace ahg = ::android::hardware::gnss;
namespace ahg20 = ahg::V2_0;
namespace ahg10 = ahg::V1_0;

using ::android::sp;
using ::android::hardware::hidl_string;
using ::android::hardware::Return;

struct AGnssRil20 : public ahg20::IAGnssRil {
    // Methods from ::android::hardware::gnss::V2_0::IAGnssRil follow.
    Return<bool> updateNetworkState_2_0(const ahg20::IAGnssRil::NetworkAttributes& attributes) override;

    // Methods from ::android::hardware::gnss::V1_0::IAGnssRil follow.
    Return<void> setCallback(const sp<ahg10::IAGnssRilCallback>& callback) override;
    Return<void> setRefLocation(const ahg10::IAGnssRil::AGnssRefLocation& agnssReflocation) override;
    Return<bool> setSetId(ahg10::IAGnssRil::SetIDType type, const hidl_string& setid) override;
    Return<bool> updateNetworkState(bool connected, ahg10::IAGnssRil::NetworkType type,
                                    bool roaming) override;
    Return<bool> updateNetworkAvailability(bool available, const hidl_string& apn) override;
};

}  // namespace goldfish
