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

#include "gnss.h"
#include "gnss_configuration.h"
#include "agnss.h"
#include "agnss_ril.h"
#include "gnss_measurement.h"
#include "measurement_corrections.h"
#include "gnss_visibility_control.h"
#include "gnss_batching.h"
#include "gnss_geo_fencing.h"
#include "gnss_ni.h"
#include "gnss_nav_message.h"
#include "gnss_xtra.h"

namespace goldfish {

Return<sp<ahg20::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration_2_0() {
    return getExtensionGnssConfigurationImpl();
}

Return<sp<ahg20::IGnssDebug>> Gnss20::getExtensionGnssDebug_2_0() {
    return getExtensionGnssDebugImpl();
}

Return<sp<ahg20::IAGnss>> Gnss20::getExtensionAGnss_2_0() {
    return sp<AGnss20>::make();
}

Return<sp<ahg20::IAGnssRil>> Gnss20::getExtensionAGnssRil_2_0() {
    return getExtensionAGnssRilImpl();
}

Return<sp<ahg20::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement_2_0() {
    return getExtensionGnssMeasurementImpl();
}

Return<bool> Gnss20::setCallback_2_0(const sp<ahg20::IGnssCallback>& callback) {
    m_callback20 = callback;
    return true;
}

Return<sp<ahgmc10::IMeasurementCorrections>> Gnss20::getExtensionMeasurementCorrections() {
    return sp<MeasurementCorrections10>::make();
}

Return<sp<vc10::IGnssVisibilityControl>> Gnss20::getExtensionVisibilityControl() {
    return sp<GnssVisibilityControl10>::make();
}

Return<sp<ahg20::IGnssBatching>> Gnss20::getExtensionGnssBatching_2_0() {
    return sp<GnssBatching20>::make();
}

Return<bool> Gnss20::injectBestLocation_2_0(const ahg20::GnssLocation& location) {
    return injectBestLocationImpl(location.v1_0, location.elapsedRealtime);
}

Return<bool> Gnss20::setCallback_1_1(const sp<ahg11::IGnssCallback>& callback) {
    m_callback11 = callback;
    return true;
}

Return<bool> Gnss20::setPositionMode_1_1(ahg10::IGnss::GnssPositionMode mode,
                                         ahg10::IGnss::GnssPositionRecurrence recurrence,
                                         uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                         uint32_t preferredTimeMs, bool lowPowerMode) {
    return false;
}

Return<sp<ahg11::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration_1_1() {
    return getExtensionGnssConfigurationImpl();
}

Return<sp<ahg11::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement_1_1() {
    return getExtensionGnssMeasurementImpl();
}

Return<bool> Gnss20::injectBestLocation(const ahg10::GnssLocation& location) {
    return injectBestLocationImpl(location, {});
}

Return<bool> Gnss20::setCallback(const sp<ahg10::IGnssCallback>& callback) {
    m_callback10 = callback;
    return true;
}

Return<bool> Gnss20::start() {
    return false;
}

Return<bool> Gnss20::stop() {
    return false;
}

Return<void> Gnss20::cleanup() {
    return {};
}

Return<bool> Gnss20::injectTime(int64_t timeMs, int64_t timeReferenceMs,
                                int32_t uncertaintyMs) {
    return false;
}

Return<bool> Gnss20::injectLocation(double latitudeDegrees, double longitudeDegrees,
                                    float accuracyMeters) {
    return false;
}

Return<void> Gnss20::deleteAidingData(ahg10::IGnss::GnssAidingData aidingDataFlags) {
    return {};
}

Return<bool> Gnss20::setPositionMode(ahg10::IGnss::GnssPositionMode mode,
                                     ahg10::IGnss::GnssPositionRecurrence recurrence,
                                     uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                     uint32_t preferredTimeMs) {
    return false;
}

Return<sp<ahg10::IAGnssRil>> Gnss20::getExtensionAGnssRil() {
    return getExtensionAGnssRilImpl();
}

Return<sp<ahg10::IGnssGeofencing>> Gnss20::getExtensionGnssGeofencing() {
    return sp<GnssGeofencing10>::make();
}

Return<sp<ahg10::IAGnss>> Gnss20::getExtensionAGnss() {
    return sp<AGnss10>::make();
}

Return<sp<ahg10::IGnssNi>> Gnss20::getExtensionGnssNi() {
    return sp<GnssNi10>::make();
}

Return<sp<ahg10::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement() {
    return getExtensionGnssMeasurementImpl();
}

Return<sp<ahg10::IGnssNavigationMessage>> Gnss20::getExtensionGnssNavigationMessage() {
    return sp<GnssNavigationMessage10>::make();
}

Return<sp<ahg10::IGnssXtra>> Gnss20::getExtensionXtra() {
    return sp<GnssXtra10>::make();
}

Return<sp<ahg10::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration() {
    return getExtensionGnssConfigurationImpl();
}

Return<sp<ahg10::IGnssDebug>> Gnss20::getExtensionGnssDebug() {
    return getExtensionGnssDebugImpl();
}

Return<sp<ahg10::IGnssBatching>> Gnss20::getExtensionGnssBatching() {
    return getExtensionGnssBatchingImpl();
}

////////////////////////////////////////////////////////////////////////////////
sp<ahg20::IGnssConfiguration> Gnss20::getExtensionGnssConfigurationImpl() {
    return sp<GnssConfiguration20>::make(this);
}

sp<ahg20::IGnssDebug> Gnss20::getExtensionGnssDebugImpl() {
    return nullptr;
}

sp<ahg20::IAGnssRil> Gnss20::getExtensionAGnssRilImpl() {
    return sp<AGnssRil20>::make();
}

sp<ahg20::IGnssMeasurement> Gnss20::getExtensionGnssMeasurementImpl() {
    return sp<GnssMeasurement20>::make();
}

sp<ahg20::IGnssBatching> Gnss20::getExtensionGnssBatchingImpl() {
    return sp<GnssBatching20>::make();
}

bool Gnss20::injectBestLocationImpl(const ahg10::GnssLocation& location,
                                    const ahg20::ElapsedRealtime ert) {
    return false;
}

}  // namespace goldfish
