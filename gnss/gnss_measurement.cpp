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

#include <chrono>
#include "gnss_measurement.h"
#include "util.h"

namespace goldfish {
using ::android::hardware::hidl_vec;
using GnssMeasurementT20 = ahg20::IGnssMeasurementCallback::GnssMeasurement;

namespace {
void initGnssData(GnssData20& data,
                  int64_t elapsedRealtimeNs,
                  int64_t timeNs,
                  int64_t fullBiasNs,
                  double biasUncertaintyNs,
                  size_t nMeasurements) {
    data.elapsedRealtime.flags = ahg20::ElapsedRealtimeFlags::HAS_TIMESTAMP_NS | 0;
    data.elapsedRealtime.timestampNs = static_cast<uint64_t>(elapsedRealtimeNs);
    data.clock.timeNs = timeNs;
    data.clock.fullBiasNs = fullBiasNs;
    data.clock.biasUncertaintyNs = biasUncertaintyNs;
    data.measurements.resize(nMeasurements);
}

GnssMeasurementT20 makeGnssMeasurementT20(int svid,
                                          int state,
                                          int64_t receivedSvTimeInNs,
                                          int64_t receivedSvTimeUncertaintyInNs,
                                          double cN0DbHz,
                                          double pseudorangeRateMps,
                                          double pseudorangeRateUncertaintyMps,
                                          int accumulatedDeltaRangeState,
                                          double accumulatedDeltaRangeM,
                                          double accumulatedDeltaRangeUncertaintyM,
                                          int multipathIndicator,
                                          int constellation) {
    using GnssMeasurementFlags10 = ahg10::IGnssMeasurementCallback::GnssMeasurementFlags;
    using GnssMultipathIndicator10 = ahg10::IGnssMeasurementCallback::GnssMultipathIndicator;
    using GnssAccumulatedDeltaRangeState11 = ahg11::IGnssMeasurementCallback::GnssAccumulatedDeltaRangeState;
    using GnssMeasurementState20 = ahg20::IGnssMeasurementCallback::GnssMeasurementState;

    GnssMeasurementT20 m20;
    auto& m11 = m20.v1_1;
    auto& m10 = m11.v1_0;

    m10.flags = GnssMeasurementFlags10::HAS_CARRIER_FREQUENCY | 0;
    m10.svid = svid;
    m10.receivedSvTimeInNs = receivedSvTimeInNs;
    m10.receivedSvTimeUncertaintyInNs = receivedSvTimeUncertaintyInNs;
    m10.cN0DbHz = cN0DbHz;
    m10.pseudorangeRateMps = pseudorangeRateMps;
    m10.pseudorangeRateUncertaintyMps = pseudorangeRateUncertaintyMps;
    m10.accumulatedDeltaRangeM = accumulatedDeltaRangeM;
    m10.accumulatedDeltaRangeUncertaintyM = accumulatedDeltaRangeUncertaintyM;
    m10.carrierFrequencyHz = 1.59975e+09;
    m10.multipathIndicator = static_cast<GnssMultipathIndicator10>(multipathIndicator);
    m11.accumulatedDeltaRangeState =
        GnssAccumulatedDeltaRangeState11::ADR_STATE_UNKNOWN | accumulatedDeltaRangeState;
    m20.codeType = "UNKNOWN";
    m20.state = GnssMeasurementState20::STATE_UNKNOWN | state;
    m20.constellation = static_cast<ahg20::GnssConstellationType>(constellation);

    return m20;
}
}  // namespace

GnssMeasurement20::GnssMeasurement20() {
    m_gnssData.resize(1);

    initGnssData(m_gnssData[0], 139286, 116834000000, -1189181444165780000, 5.26068202130163, 7);
    m_gnssData[0].measurements[0] = makeGnssMeasurementT20(2,  16,    116014039894, 1000000000,                7, -751.891369226893, 299792458,          2, -10.511825207283,  3.40282346638528E+38, 0, 1);
    m_gnssData[0].measurements[1] = makeGnssMeasurementT20(3,  47, 144760930154202,         10, 38.8931312561035, -61.9620721104448, 0.0548015903998176, 1, -2405.83772380787, 0.00103206990752369,  0, 1);
    m_gnssData[0].measurements[2] = makeGnssMeasurementT20(6,  47, 144760925067382,         13, 37.1703186035156, -579.499713867823, 0.0655085158998835, 1, -25409.967000263,  0.00125848990865051,  0, 1);
    m_gnssData[0].measurements[3] = makeGnssMeasurementT20(12, 47, 144760924947477,         37, 27.9176559448242,  122.610844923696, 0.18832273000956,   1, 4300.24448996742,  0.00344275892712175,  0, 1);
    m_gnssData[0].measurements[4] = makeGnssMeasurementT20(14, 39, 144760923656724,         14, 36.3178482055664,  394.237943523978, 0.071916163342136,  1, 10642.491317665,   0.00138826784677803,  0, 1);
    m_gnssData[0].measurements[5] = makeGnssMeasurementT20(17, 47, 144760922078223,         11, 38.3897819519043,  436.162568797948, 0.0565095450060433, 1, 13795.2318300202,  0.00109364546369761,  0, 1);
    m_gnssData[0].measurements[6] = makeGnssMeasurementT20(19, 47, 144760925711205,        166, 33.1569519042968,  269.934725701027, 0.103564353631832,  1, 19116.9523026018,  0.00199764384888112,  1, 1);
}

GnssMeasurement20::~GnssMeasurement20() {
    if (m_isRunning) {
        stopLocked();
    }
}

Return<GnssMeasurementStatus10>
GnssMeasurement20::setCallback_2_0(const sp<ahg20::IGnssMeasurementCallback>& callback,
                                   bool enableFullTracking) {
    (void)enableFullTracking;
    if (callback == nullptr) {
        return GnssMeasurementStatus10::ERROR_GENERIC;
    }

    std::unique_lock<std::mutex> lock(m_mtx);
    if (m_isRunning) {
        stopLocked();
    }

    m_callback = callback;
    startLocked();

    return GnssMeasurementStatus10::SUCCESS;
}

Return<void> GnssMeasurement20::close() {
    std::unique_lock<std::mutex> lock(m_mtx);
    if (m_isRunning) {
        stopLocked();
    }

    m_callback = nullptr;
    return {};
}

void GnssMeasurement20::startLocked() {
    m_thread = std::thread([this](){
        while (m_isRunning) {
            update();
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    });
    m_isRunning = true;
}

void GnssMeasurement20::stopLocked() {
    m_isRunning = false;
    m_thread.join();
}

void GnssMeasurement20::update() {
    std::unique_lock<std::mutex> lock(m_mtx);
    m_callback->gnssMeasurementCb_2_0(m_gnssData[m_gnssDataIndex]);
    m_gnssDataIndex = (m_gnssDataIndex + 1) % m_gnssData.size();

}

/// old and deprecated /////////////////////////////////////////////////////////
Return<GnssMeasurementStatus10> GnssMeasurement20::setCallback_1_1(const sp<ahg11::IGnssMeasurementCallback>&, bool) {
    return GnssMeasurementStatus10::ERROR_GENERIC;
}

Return<GnssMeasurementStatus10> GnssMeasurement20::setCallback(const sp<ahg10::IGnssMeasurementCallback>&) {
    return GnssMeasurementStatus10::ERROR_GENERIC;
}

}  // namespace goldfish
