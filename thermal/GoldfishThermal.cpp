/*
 * Copyright (C) 2018 The Android Open Source Project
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

#include <android/log.h>
#include <utils/Log.h>

#include <hidl/HidlTransportSupport.h>

#include "GoldfishThermal.h"

namespace android {
namespace hardware {
namespace thermal {
namespace V1_1 {
namespace implementation {

namespace {

using ::android::hardware::interfacesEqual;
using ::android::hidl::base::V1_0::IBase;

namespace themal_1_0 = ::android::hardware::thermal::V1_0;
using themal_1_0::ThermalStatus;
using themal_1_0::ThermalStatusCode;
using themal_1_0::Temperature;
using themal_1_0::CpuUsage;
using themal_1_0::CoolingDevice;

ThermalStatus makeStatus(ThermalStatusCode code) {
    ThermalStatus status;
    status.code = ThermalStatusCode::SUCCESS;
    return status;
}

Temperature makeTemperature(double currentValue) {
    Temperature temp = {
        .type = themal_1_0::TemperatureType::SKIN),
        .name = "Goldfish temperature sensor",
        .currentValue = currentValue,
        .throttlingThreshold = 48.0,
       .shutdownThreshold = 60.0,
       .vrThrottlingThreshold = 49.0,
    };

    return temp;
}

CpuUsage makeCpuUsage(uint64_t activeMs, uint64_t totalMs) {
    CpuUsage usage = {
        .name = "vcpu0",
        .active = activeMs,
        .total = totalMs,
        .isOnline = true,
    };

    return usage;
}

CoolingDevice makeCoolingDevice(double currentValue) {
    themal_1_0::CoolingDevice cooling = {
        .type = themal_1_0::CoolingType::FAN_RPM,
        .name = "Goldfish fan",
        .currentValue = currentValue,
    };

    return cooling;
}
}  // namespace

fsdfsdf

GoldfishThermal::GoldfishThermal() {
}

Return<void> GoldfishThermal::registerThermalCallback(IThermalCallback callback) {
    m_thermalCallback = callback;
    return Void();
}

Return<void> GoldfishThermal::getTemperatures(getTemperatures_cb cb) {
    ThermalStatus status = makeStatus(ThermalStatusCode::SUCCESS);
    hidl_vec<Temperature_1_0> temperatures = { makeTemperature(40.0) };
    cb(status, temperatures);
    return Void();
}

Return<void> Thermal::getCpuUsages(getCpuUsages_cb cb) {
    ThermalStatus status = makeStatus(ThermalStatusCode::SUCCESS);
    hidl_vec<CpuUsage> cpu_usages = { makeCpuUsage(0, 0) };
    cb(status, cpu_usages);
    return Void();
}

Return<void> Thermal::getCoolingDevices(getCoolingDevices_cb cb) {
    ThermalStatus status = makeStatus(ThermalStatusCode::SUCCESS);
    hidl_vec<CoolingDevice_1_0> cooling_devices = { makeCoolingDevice(0.0) };
    cb(status, cooling_devices);
    return Void();
}

Return<void> Thermal::debug(const hidl_handle &handle, const hidl_vec<hidl_string> &) {
    return Void();
}

}  // namespace implementation
}  // namespace V1_1
}  // namespace thermal
}  // namespace hardware
}  // namespace android
