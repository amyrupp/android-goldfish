/*
 * Copyright (C) 2017 The Android Open Source Project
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

#include <android/hardware/thermal/1.1/IThermal.h>
#include <hidl/Status.h>

namespace android {
namespace hardware {
namespace thermal {
namespace V1_1 {
namespace implementation {

using ::android::sp;
using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::thermal::V1_1::IThermal;
using ::android::hardware::thermal::V1_1::IThermalCallback;

class GoldfishThermal : public IThermal {
  public:
    GoldfishThermal();
    ~GoldfishThermal() = default;
    GoldfishThermal(const GoldfishThermal &) = delete;
    void operator=(const GoldfishThermal &) = delete;

    // V1_1::IThermal
    Return<void> registerThermalCallback(const sp<IThermalCallback> &callback) override;

    // V1_0::IThermal
    Return<void> getTemperatures(getTemperatures_cb cb) override;
    Return<void> getCpuUsages(getCpuUsages_cb cb) override;
    Return<void> getCoolingDevices(getCoolingDevices_cb cb) override;

    // V1_0::IBase
    Return<void> debug(const hidl_handle &fd, const hidl_vec<hidl_string> &args) override;

  private:
    sp<IThermalCallback> m_thermalCallback;
};

}  // namespace implementation
}  // namespace V1_1
}  // namespace thermal
}  // namespace hardware
}  // namespace android

