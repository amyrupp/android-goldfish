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

#include <log/log.h>

#include "gnss.h"
#include "gnss_configuration.h"
#include "agnss.h"
#include "agnss_ril.h"
#include "gnss_measurement.h"
#include "measurement_corrections.h"
#include "gnss_visibility_control.h"
#include "gnss_geo_fencing.h"
#include "gnss_ni.h"
#include "gnss_nav_message.h"
#include "gnss_xtra.h"

namespace {
constexpr char kGnssDeviceName[] = "Android Studio Emulator GPS";
};

namespace goldfish {

Return<sp<ahg20::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //getExtensionGnssConfigurationImpl();
}

Return<sp<ahg20::IGnssDebug>> Gnss20::getExtensionGnssDebug_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //getExtensionGnssDebugImpl();
}

Return<sp<ahg20::IAGnss>> Gnss20::getExtensionAGnss_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<AGnss20>::make();
}

Return<sp<ahg20::IAGnssRil>> Gnss20::getExtensionAGnssRil_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; // getExtensionAGnssRilImpl();
}

Return<sp<ahg20::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssMeasurement20>::make();  // only one version returns non-null
}

Return<bool> Gnss20::setCallback_2_0(const sp<ahg20::IGnssCallback>& callback) {
    if (callback == nullptr) {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    } else if (open()) {
        using Capabilities = ahg20::IGnssCallback::Capabilities;
        callback->gnssSetCapabilitiesCb_2_0(Capabilities::MEASUREMENTS | 0);
        //callback->gnssSvStatusCb_2_0(); TODO
        callback->gnssNameCb(kGnssDeviceName);
        callback->gnssSetSystemInfoCb({.yearOfHw = 2020});

        m_dataSink.setCallback20(callback);
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return true;
    } else {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    }
}

Return<sp<ahgmc10::IMeasurementCorrections>> Gnss20::getExtensionMeasurementCorrections() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<MeasurementCorrections10>::make();
}

Return<sp<vc10::IGnssVisibilityControl>> Gnss20::getExtensionVisibilityControl() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssVisibilityControl10>::make();
}

Return<sp<ahg20::IGnssBatching>> Gnss20::getExtensionGnssBatching_2_0() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;
}

Return<bool> Gnss20::injectBestLocation_2_0(const ahg20::GnssLocation& location) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return injectBestLocationImpl(location.v1_0, location.elapsedRealtime);
}

Return<bool> Gnss20::setCallback_1_1(const sp<ahg11::IGnssCallback>& callback) {
    if (callback == nullptr) {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    } else if (open()) {
        using Capabilities = ahg10::IGnssCallback::Capabilities;
        callback->gnssSetCapabilitesCb(Capabilities::MEASUREMENTS | 0);
        callback->gnssNameCb(kGnssDeviceName);
        callback->gnssSetSystemInfoCb({.yearOfHw = 2020});
        //callback->gnssSvStatusCb() TODO

        m_dataSink.setCallback11(callback);
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return true;
    } else {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    }
}

Return<bool> Gnss20::setPositionMode_1_1(ahg10::IGnss::GnssPositionMode mode,
                                         ahg10::IGnss::GnssPositionRecurrence recurrence,
                                         uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                         uint32_t preferredTimeMs, bool lowPowerMode) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return true;
}

Return<sp<ahg11::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration_1_1() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //getExtensionGnssConfigurationImpl();
}

Return<sp<ahg11::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement_1_1() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;  // MUST nullptr
}

Return<bool> Gnss20::injectBestLocation(const ahg10::GnssLocation& location) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return injectBestLocationImpl(location, {});
}

Return<bool> Gnss20::setCallback(const sp<ahg10::IGnssCallback>& callback) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);

    if (callback == nullptr) {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    } else if (open()) {
        using Capabilities = ahg10::IGnssCallback::Capabilities;
        callback->gnssSetCapabilitesCb(Capabilities::MEASUREMENTS | 0);
        callback->gnssSetSystemInfoCb({.yearOfHw = 2020});
        //callback->gnssSvStatusCb() TODO

        m_dataSink.setCallback10(callback);
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return true;
    } else {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    }
}

Return<bool> Gnss20::start() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_gnssHwConnMtx);
    if (m_gnssHwConn) {
        return m_gnssHwConn->start();
    } else {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    }
}

Return<bool> Gnss20::stop() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);

    std::unique_lock<std::mutex> lock(m_gnssHwConnMtx);
    if (m_gnssHwConn) {
        return m_gnssHwConn->stop();
    } else {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return false;
    }
}

Return<void> Gnss20::cleanup() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);

    {
        std::unique_lock<std::mutex> lock(m_gnssHwConnMtx);
        m_gnssHwConn.reset();
    }

    m_dataSink.cleanup();

    return {};
}

Return<bool> Gnss20::injectTime(int64_t timeMs, int64_t timeReferenceMs,
                                int32_t uncertaintyMs) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return true;
}

Return<bool> Gnss20::injectLocation(double latitudeDegrees, double longitudeDegrees,
                                    float accuracyMeters) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return true;
}

Return<void> Gnss20::deleteAidingData(ahg10::IGnss::GnssAidingData aidingDataFlags) {
    return {};
}

Return<bool> Gnss20::setPositionMode(ahg10::IGnss::GnssPositionMode mode,
                                     ahg10::IGnss::GnssPositionRecurrence recurrence,
                                     uint32_t minIntervalMs, uint32_t preferredAccuracyMeters,
                                     uint32_t preferredTimeMs) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return true;
}

Return<sp<ahg10::IAGnssRil>> Gnss20::getExtensionAGnssRil() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return getExtensionAGnssRilImpl();
}

Return<sp<ahg10::IGnssGeofencing>> Gnss20::getExtensionGnssGeofencing() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssGeofencing10>::make();
}

Return<sp<ahg10::IAGnss>> Gnss20::getExtensionAGnss() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;  // MUST, deprecated
}

Return<sp<ahg10::IGnssNi>> Gnss20::getExtensionGnssNi() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssNi10>::make();
}

Return<sp<ahg10::IGnssMeasurement>> Gnss20::getExtensionGnssMeasurement() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;  // MUST nullptr
}

Return<sp<ahg10::IGnssNavigationMessage>> Gnss20::getExtensionGnssNavigationMessage() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssNavigationMessage10>::make();
}

Return<sp<ahg10::IGnssXtra>> Gnss20::getExtensionXtra() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //sp<GnssXtra10>::make();
}

Return<sp<ahg10::IGnssConfiguration>> Gnss20::getExtensionGnssConfiguration() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return getExtensionGnssConfigurationImpl();
}

Return<sp<ahg10::IGnssDebug>> Gnss20::getExtensionGnssDebug() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr; //getExtensionGnssDebugImpl();
}

Return<sp<ahg10::IGnssBatching>> Gnss20::getExtensionGnssBatching() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;
}

////////////////////////////////////////////////////////////////////////////////
bool Gnss20::open() {
    std::unique_lock<std::mutex> lock(m_gnssHwConnMtx);
    if (m_gnssHwConn) {
        ALOGE("rkir555 %s:%d", __func__, __LINE__);
        return true;
    } else {
        auto conn = std::make_unique<GnssHwConn>(&m_dataSink);
        if (conn->ok()) {
            m_gnssHwConn = std::move(conn);
            ALOGE("rkir555 %s:%d", __func__, __LINE__);
            return true;
        } else {
            ALOGE("rkir555 %s:%d", __func__, __LINE__);
            return false;
        }
    }
}

sp<ahg20::IGnssConfiguration> Gnss20::getExtensionGnssConfigurationImpl() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return sp<GnssConfiguration20>::make(this);
}

sp<ahg20::IGnssDebug> Gnss20::getExtensionGnssDebugImpl() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return nullptr;
}

sp<ahg20::IAGnssRil> Gnss20::getExtensionAGnssRilImpl() {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return sp<AGnssRil20>::make();
}

bool Gnss20::injectBestLocationImpl(const ahg10::GnssLocation& location,
                                    const ahg20::ElapsedRealtime ert) {
    ALOGE("rkir555 %s:%d", __func__, __LINE__);
    return true;
}

}  // namespace goldfish
