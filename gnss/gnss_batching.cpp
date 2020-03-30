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

#include "gnss_batching.h"

namespace goldfish {

Return<bool> GnssBatching20::init_2_0(const sp<ahg20::IGnssBatchingCallback>& callback) {
    return false;
}

Return<bool> GnssBatching20::init(const sp<ahg10::IGnssBatchingCallback>& callback) {
    return false;
}

Return<uint16_t> GnssBatching20::getBatchSize() {
    return 0;
}

Return<bool> GnssBatching20::start(const ahg10::IGnssBatching::Options& options) {
    return false;
}

Return<void> GnssBatching20::flush() {
    return {};
}

Return<bool> GnssBatching20::stop() {
    return false;
}

Return<void> GnssBatching20::cleanup() {
    return {};
}

}  // namespace goldfish
