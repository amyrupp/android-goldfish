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
#include <android/hardware/gnss/1.0/IGnssXtra.h>

namespace goldfish {
namespace ahg = ::android::hardware::gnss;
namespace ahg10 = ahg::V1_0;

using ::android::sp;
using ::android::hardware::hidl_string;
using ::android::hardware::Return;

struct GnssXtra10 : public ahg10::IGnssXtra {
    Return<bool> setCallback(const sp<ahg10::IGnssXtraCallback>& callback) override;
    Return<bool> injectXtraData(const hidl_string& xtraData) override;
};

}  // namespace goldfish
