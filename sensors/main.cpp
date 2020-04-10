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
#include <hidl/HidlLazyUtils.h>
#include <hidl/HidlTransportSupport.h>
#include <android/hardware/sensors/2.0/ISensors.h>

namespace {
namespace ahs = ::android::hardware::sensors;
namespace ahs20 = ahs::V2_0;
namespace ahs10 = ahs::V1_0;

using ISensorsCallback20 = ahs20::ISensorsCallback;

using Result10 = ahs10::Result;
using OperationMode10 = ahs10::OperationMode;
using Event10 = ahs10::Event;
using SharedMemInfo10 = ahs10::SharedMemInfo;
using RateLevel10 = ahs10::RateLevel;

using ::android::sp;
using ::android::hardware::Return;
using ::android::hardware::MQDescriptorSync;

struct Sensors20 : ahs20::ISensors {

    Return<void> getSensorsList(getSensorsList_cb _hidl_cb) override {
        return {};
    }

    Return<Result10> setOperationMode(OperationMode10 mode) override {
        return Result10::OK;
    }

    Return<Result10> activate(int32_t sensorHandle, bool enabled) override {
        return Result10::OK;
    }

    Return<Result10> initialize(const MQDescriptorSync<Event10>& eventQueueDescriptor,
                                const MQDescriptorSync<uint32_t>& wakeLockDescriptor,
                                const sp<ISensorsCallback20>& sensorsCallback) override {
        return Result10::OK;
    }

    Return<Result10> batch(int32_t sensorHandle,
                           int64_t samplingPeriodNs,
                           int64_t maxReportLatencyNs) override {
        return Result10::OK;
    }

    Return<Result10> flush(int32_t sensorHandle) override {
        return Result10::OK;
    }

    Return<Result10> injectSensorData(const Event10& event) override {
        return Result10::OK;
    }

    Return<void> registerDirectChannel(const SharedMemInfo10& mem,
                                       registerDirectChannel_cb _hidl_cb) override {
        return {};
    }

    Return<Result10> unregisterDirectChannel(int32_t channelHandle) override {
        return Result10::OK;
    }

    Return<void> configDirectReport(int32_t sensorHandle,
                                    int32_t channelHandle,
                                    RateLevel10 rate,
                                    configDirectReport_cb _hidl_cb) override {
        return {};
    }
};

}  // namespace

int main(int /* argc */, char* /* argv */ []) {
    sp<Sensors20> sensors(new Sensors20);
    ::android::hardware::configureRpcThreadpool(1, true);

    auto serviceRegistrar = ::android::hardware::LazyServiceRegistrar::getInstance();

    CHECK_EQ(serviceRegistrar.registerService(sensors), ::android::OK)
        << "Failed to register sensors HAL";

    ::android::hardware::joinRpcThreadpool();
}
