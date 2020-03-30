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
#include <android/hardware/gnss/2.0/IGnssBatching.h>

namespace goldfish {
namespace ahg = ::android::hardware::gnss;
namespace ahg10 = ahg::V1_0;
namespace ahg20 = ahg::V2_0;

using ::android::sp;
using ::android::hardware::Return;

struct GnssBatching20 : public ahg20::IGnssBatching {
    // Methods from V2_0::IGnssBatching follow.
    Return<bool> init_2_0(const sp<ahg20::IGnssBatchingCallback>& callback) override;

    // Methods from ::android::hardware::gnss::V1_0::IGnssBatching follow.
    Return<bool> init(const sp<ahg10::IGnssBatchingCallback>& callback) override;
    Return<uint16_t> getBatchSize() override;
    Return<bool> start(const ahg10::IGnssBatching::Options& options) override;
    Return<void> flush() override;
    Return<bool> stop() override;
    Return<void> cleanup() override;
};

}  // namespace goldfish
