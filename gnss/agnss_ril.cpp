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

#include "agnss_ril.h"

namespace goldfish {

Return<bool> AGnssRil20::updateNetworkState_2_0(const ahg20::IAGnssRil::NetworkAttributes& attributes) {
    return false;
}

Return<void> AGnssRil20::setCallback(const sp<ahg10::IAGnssRilCallback>&) {
    return {};
}

Return<void> AGnssRil20::setRefLocation(const ahg10::IAGnssRil::AGnssRefLocation&) {
    return {};
}

Return<bool> AGnssRil20::setSetId(ahg10::IAGnssRil::SetIDType, const hidl_string&) {
    return false;
}

Return<bool> AGnssRil20::updateNetworkState(bool, ahg10::IAGnssRil::NetworkType, bool) {
    return false;
}

Return<bool> AGnssRil20::updateNetworkAvailability(bool, const hidl_string&) {
    return false;
}

}  // namespace goldfish
