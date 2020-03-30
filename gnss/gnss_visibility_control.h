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
#include <android/hardware/gnss/visibility_control/1.0/IGnssVisibilityControl.h>

namespace goldfish {
namespace ahg = ::android::hardware::gnss;
namespace vc10 = ahg::visibility_control::V1_0;

using ::android::sp;
using ::android::hardware::hidl_vec;
using ::android::hardware::hidl_string;
using ::android::hardware::Return;

struct GnssVisibilityControl10 : public vc10::IGnssVisibilityControl {
    Return<bool> enableNfwLocationAccess(const hidl_vec<hidl_string>& proxyApps) override;
    Return<bool> setCallback(const sp<vc10::IGnssVisibilityControlCallback>& callback) override;
};

}  // namespace goldfish
