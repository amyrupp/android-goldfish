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

#include "gnss_geo_fencing.h"

namespace goldfish {

Return<void> GnssGeofencing10::setCallback(const sp<ahg10::IGnssGeofenceCallback>& callback) {
    return {};
}

Return<void> GnssGeofencing10::addGeofence(int32_t geofenceId,
                                           double latitudeDegrees,
                                           double longitudeDegrees,
                                           double radiusMeters,
                                           ahg10::IGnssGeofenceCallback::GeofenceTransition lastTransition,
                                           int32_t monitorTransitions,
                                           uint32_t notificationResponsivenessMs,
                                           uint32_t unknownTimerMs) {
    return {};
}

Return<void> GnssGeofencing10::pauseGeofence(int32_t geofenceId) {
    return {};
}

Return<void> GnssGeofencing10::resumeGeofence(int32_t geofenceId, int32_t monitorTransitions) {
    return {};
}

Return<void> GnssGeofencing10::removeGeofence(int32_t geofenceId) {
    return {};
}

}  // namespace goldfish
