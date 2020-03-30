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

#include <android-base/logging.h>
#include <android/hardware/gnss/2.0/IGnss.h>
#include <hidl/HidlSupport.h>
#include <hidl/HidlLazyUtils.h>
#include <hidl/HidlTransportSupport.h>

namespace {
using ::android::sp;
using ::android::hardware::Return;

namespace ahg = ::android::hardware::gnss;

using IGnss20 = ahg::V2_0::IGnss;
using IGnssConfiguration20 = ahg::V2_0::IGnssConfiguration;
using IGnssDebug20 = ahg::V2_0::IGnssDebug;
using IAGnss20 = ahg::V2_0::IAGnss;
using IAGnssRil20 = ahg::V2_0::IAGnssRil;
using IGnssMeasurement20 = ahg::V2_0::IGnssMeasurement;
using IGnssCallback20 = ahg::V2_0::IGnssCallback;
using IGnssBatching20 = ahg::V2_0::IGnssBatching;
using GnssLocation20 = ahg::V2_0::GnssLocation;

using IGnssCallback11 = ahg::V1_1::IGnssCallback;
using IGnssConfiguration11 = ahg::V1_1::IGnssConfiguration;
using IGnssMeasurement11 = ahg::V1_1::IGnssMeasurement;

using IGnss10 = ahg::V1_0::IGnss;
using GnssLocation10 = ahg::V1_0::GnssLocation;
using IGnssCallback10 = ahg::V1_0::IGnssCallback;
using IAGnssRil10 = ahg::V1_0::IAGnssRil;
using IGnssGeofencing10 = ahg::V1_0::IGnssGeofencing;
using IAGnss10 = ahg::V1_0::IAGnss;
using IGnssNi10 = ahg::V1_0::IGnssNi;
using IGnssMeasurement10 = ahg::V1_0::IGnssMeasurement;
using IGnssNavigationMessage10 = ahg::V1_0::IGnssNavigationMessage;
using IGnssXtra10 = ahg::V1_0::IGnssXtra;
using IGnssConfiguration10 = ahg::V1_0::IGnssConfiguration;
using IGnssDebug10 = ahg::V1_0::IGnssDebug;
using IGnssBatching10 = ahg::V1_0::IGnssBatching;

namespace ahgmc = ahg::measurement_corrections;
using IMeasurementCorrections10 = ahgmc::V1_0::IMeasurementCorrections;

namespace ahgvc = ahg::visibility_control;
using IGnssVisibilityControl10 = ahgvc::V1_0::IGnssVisibilityControl;

struct GoldfishGnss : public IGnss20 {
    // Methods from V2_0::IGnss follow.
    Return<sp<IGnssConfiguration20>> getExtensionGnssConfiguration_2_0() override { return nullptr; }
    Return<sp<IGnssDebug20>> getExtensionGnssDebug_2_0() override { return nullptr; }
    Return<sp<IAGnss20>> getExtensionAGnss_2_0() override { return nullptr; }
    Return<sp<IAGnssRil20>> getExtensionAGnssRil_2_0() override { return nullptr; }
    Return<sp<IGnssMeasurement20>> getExtensionGnssMeasurement_2_0() override { return nullptr; }
    Return<bool> setCallback_2_0(const sp<IGnssCallback20>& callback) override { return false; }
    Return<sp<IMeasurementCorrections10>> getExtensionMeasurementCorrections() override { return nullptr; }
    Return<sp<IGnssVisibilityControl10>> getExtensionVisibilityControl() override { return nullptr; }
    Return<sp<IGnssBatching20>> getExtensionGnssBatching_2_0() override { return nullptr; }
    Return<bool> injectBestLocation_2_0(const GnssLocation20& location) override { return false; }

    // Methods from V1_1::IGnss follow.
    Return<bool> setCallback_1_1(const sp<IGnssCallback11>& callback) override { return false; }
    Return<bool> setPositionMode_1_1(IGnss10::GnssPositionMode mode,
                                     IGnss10::GnssPositionRecurrence recurrence,
                                     uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                     uint32_t preferredTimeMs, bool lowPowerMode) override { return false; }
    Return<sp<IGnssConfiguration11>> getExtensionGnssConfiguration_1_1() override { return nullptr; }
    Return<sp<IGnssMeasurement11>> getExtensionGnssMeasurement_1_1() override { return nullptr; }
    Return<bool> injectBestLocation(const GnssLocation10& location) override { return false; }

    // Methods from V1_0::IGnss follow.
    Return<bool> setCallback(const sp<IGnssCallback10>& callback) override { return false; }
    Return<bool> start() override { return false; }
    Return<bool> stop() override { return false; }
    Return<void> cleanup() override { return {}; }
    Return<bool> injectTime(int64_t timeMs, int64_t timeReferenceMs,
                            int32_t uncertaintyMs) override { return false; }
    Return<bool> injectLocation(double latitudeDegrees, double longitudeDegrees,
                                float accuracyMeters) override { return false; }
    Return<void> deleteAidingData(IGnss10::GnssAidingData aidingDataFlags) override { return {}; }
    Return<bool> setPositionMode(IGnss10::GnssPositionMode mode,
                                 IGnss10::GnssPositionRecurrence recurrence,
                                 uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                 uint32_t preferredTimeMs) override { return false; }
    Return<sp<IAGnssRil10>> getExtensionAGnssRil() override { return nullptr; }
    Return<sp<IGnssGeofencing10>> getExtensionGnssGeofencing() override { return nullptr; }
    Return<sp<IAGnss10>> getExtensionAGnss() override { return nullptr; }
    Return<sp<IGnssNi10>> getExtensionGnssNi() override { return nullptr; }
    Return<sp<IGnssMeasurement10>> getExtensionGnssMeasurement() override { return nullptr; }
    Return<sp<IGnssNavigationMessage10>> getExtensionGnssNavigationMessage() override { return nullptr; }
    Return<sp<IGnssXtra10>> getExtensionXtra() override { return nullptr; }
    Return<sp<IGnssConfiguration10>> getExtensionGnssConfiguration() override { return nullptr; }
    Return<sp<IGnssDebug10>> getExtensionGnssDebug() override { return nullptr; }
    Return<sp<IGnssBatching10>> getExtensionGnssBatching() override { return nullptr; }
};

}  // namespace

int main(int /* argc */, char* /* argv */ []) {
    auto gnss = sp<GoldfishGnss>::make();

    ::android::hardware::configureRpcThreadpool(1, true);

    auto serviceRegistrar = ::android::hardware::LazyServiceRegistrar::getInstance();
    CHECK_EQ(serviceRegistrar.registerService(gnss), ::android::OK)
        << "Failed to register GoldfishGnss HAL";

    ::android::hardware::joinRpcThreadpool();
}
