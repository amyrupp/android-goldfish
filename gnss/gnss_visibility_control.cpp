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

#include "gnss_visibility_control.h"

namespace goldfish {

Return<bool> GnssVisibilityControl10::enableNfwLocationAccess(const hidl_vec<hidl_string>& proxyApps) {
    return false;
}

Return<bool> GnssVisibilityControl10::setCallback(const sp<vc10::IGnssVisibilityControlCallback>& callback) {
    return false;
}

}  // namespace goldfish
