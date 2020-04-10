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
#include <android-base/unique_fd.h>
#include <android/hardware/sensors/2.0/ISensors.h>
#include <hidl/HidlLazyUtils.h>
#include <hidl/HidlTransportSupport.h>
#include <thread>
#include <mutex>
#include <string_view>
#include <utils/SystemClock.h>
#include <sys/epoll.h>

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
using SensorInfo10 = ahs10::SensorInfo;
using SensorType10 = ahs10::SensorType;
using SensorFlagBits10 = ahs10::SensorFlagBits;
using SensorStatus10 = ahs10::SensorStatus;
using Event10 = ahs10::Event;
using EventPayload10 = ahs10::EventPayload;

using ::android::sp;
using ::android::base::unique_fd;
using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::MQDescriptorSync;

ssize_t qemu_pipe_read_fully(int pipe, void* buffer, ssize_t len) {
    char* p = (char*)buffer;
    while (len > 0) {
      ssize_t n = TEMP_FAILURE_RETRY(read(pipe, p, len));
      if (n < 0) return n;
      p += n;
      len -= n;
    }
    return 0;
}

ssize_t qemu_pipe_write_fully(int pipe, const void* buffer, ssize_t len) {
    const char* p = (const char*)buffer;
    while (len > 0) {
      ssize_t n = TEMP_FAILURE_RETRY(write(pipe, p, len));
      if (n < 0) return n;
      p += n;
      len -= n;
    }
    return 0;
}

int qemu_pipe_open_ns(const char* ns, const char* pipeName, const int flags) {
    int fd = TEMP_FAILURE_RETRY(open("/dev/goldfish_pipe", flags));
    if (fd < 0) {
        return -1;
    }

    char buff[64];

    int len = snprintf(buff, sizeof(buff), "pipe:%s:%s", ns, pipeName);
    if (qemu_pipe_write_fully(fd, buff, len + 1)) {
        close(fd);
        return -1;
    }

    return fd;
}

int qemud_channel_open(const char* name) {
    return qemu_pipe_open_ns("qemud", name, O_RDWR);
}

int qemud_channel_send(int pipe, const void* msg, int msglen)
{
    char  header[5];

    if (msglen < 0)
        msglen = strlen((const char*)msg);

    if (msglen == 0)
        return 0;

    snprintf(header, sizeof(header), "%04x", msglen);
    if (qemu_pipe_write_fully(pipe, header, 4)) {
        return -1;
    }

    if (qemu_pipe_write_fully(pipe, msg, msglen)) {
        return -1;
    }

    return 0;
}

int qemud_channel_recv(int pipe, void*  msg, int  msgsize)
{
    char  header[5];
    int   size;

    if (qemu_pipe_read_fully(pipe, header, 4)) {
        return -1;
    }
    header[4] = 0;

    if (sscanf(header, "%04x", &size) != 1) {
        return -1;
    }

    if (size > msgsize)
        return -1;

    if (qemu_pipe_read_fully(pipe, msg, size)) {
        return -1;
    }

    return size;
}

int epollCtlAdd(int epollFd, int fd) {
    struct epoll_event ev;
    ev.events  = EPOLLIN;
    ev.data.fd = fd;
    return TEMP_FAILURE_RETRY(epoll_ctl(epollFd, EPOLL_CTL_ADD, fd, &ev));
}

const char* testPrefix(const char* i, const char* end,
                       const char* v,
                       const char sep) {
    while (i < end) {
        if (*v == 0) {
            return (*i == sep) ? (i + 1) : nullptr;
        } else if (*v == *i) {
            ++v;
            ++i;
        } else {
            return nullptr;
        }
    }

    return nullptr;
}

constexpr char kCMD_QUIT = 'q';

constexpr char kAospVendor[] = "The Android Open Source Project";

constexpr int kSensorHandleAccelerometer = 0;
constexpr int kSensorHandleGyroscope = 1;
constexpr int kSensorHandleMagneticField = 2;
constexpr int kSensorHandleOrientation = 3;
constexpr int kSensorHandleAmbientTemperature = 4;
constexpr int kSensorHandleProximity = 5;
constexpr int kSensorHandleLight = 6;
constexpr int kSensorHandlePressure = 7;
constexpr int kSensorHandleRelativeHumidity = 8;
constexpr int kSensorHandleMagneticFieldUncalibrated = 9;
constexpr int kSensorHandleGyroscopeFieldUncalibrated = 10;

const SensorInfo10 kAllSensors[] = {
    {
        .sensorHandle = kSensorHandleAccelerometer,
        .name = "Goldfish 3-axis Accelerometer",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::ACCELEROMETER,
        .typeAsString = "android.sensor.accelerometer",
        .maxRange = 39.3,
        .resolution = 1.0 / 4032.0,
        .power = 3.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleGyroscope,
        .name = "Goldfish 3-axis Gyroscope",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::GYROSCOPE,
        .typeAsString = "android.sensor.gyroscope",
        .maxRange = 16.46,
        .resolution = 1.0 / 1000.0,
        .power = 3.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleMagneticField,
        .name = "Goldfish 3-axis Magnetic field sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::MAGNETIC_FIELD,
        .typeAsString = "android.sensor.magnetic_field",
        .maxRange = 2000.0,
        .resolution = .5,
        .power = 6.7,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleOrientation,
        .name = "Goldfish Orientation sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::ORIENTATION,
        .typeAsString = "android.sensor.orientation",
        .maxRange = 360.0,
        .resolution = 1.0,
        .power = 9.7,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleAmbientTemperature,
        .name = "Goldfish Ambient Temperature sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::AMBIENT_TEMPERATURE,
        .typeAsString = "android.sensor.ambient_temperature",
        .maxRange = 80.0,
        .resolution = 1.0,
        .power = 0.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::ON_CHANGE_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleProximity,
        .name = "Goldfish Proximity sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::PROXIMITY,
        .typeAsString = "android.sensor.proximity",
        .maxRange = 1.0,
        .resolution = 1.0,
        .power = 20.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::ON_CHANGE_MODE | SensorFlagBits10::WAKE_UP
    },
    {
        .sensorHandle = kSensorHandleLight,
        .name = "Goldfish Light sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::LIGHT,
        .typeAsString = "android.sensor.light",
        .maxRange = 40000.0,
        .resolution = 1.0,
        .power = 20.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::ON_CHANGE_MODE | 0
    },
    {
        .sensorHandle = kSensorHandlePressure,
        .name = "Goldfish Pressure sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::PRESSURE,
        .typeAsString = "android.sensor.pressure",
        .maxRange = 800.0,
        .resolution = 1.0,
        .power = 20.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleRelativeHumidity,
        .name = "Goldfish Humidity sensor",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::RELATIVE_HUMIDITY,
        .typeAsString = "android.sensor.relative_humidity",
        .maxRange = 100.0,
        .resolution = 1.0,
        .power = 20.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::ON_CHANGE_MODE | 0
    },
    {
        .sensorHandle = kSensorHandleMagneticFieldUncalibrated,
        .name = "Goldfish 3-axis Magnetic field sensor (uncalibrated)",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::MAGNETIC_FIELD_UNCALIBRATED,
        .typeAsString = "android.sensor.magnetic_field_uncalibrated",
        .maxRange = 2000.0,
        .resolution = 0.5,
        .power = 6.7,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = 0
    },
    {
        .sensorHandle = kSensorHandleGyroscopeFieldUncalibrated,
        .name = "Goldfish 3-axis Gyroscope (uncalibrated)",
        .vendor = kAospVendor,
        .version = 1,
        .type = SensorType10::GYROSCOPE_UNCALIBRATED,
        .typeAsString = "android.sensor.gyroscope_uncalibrated",
        .maxRange = 16.46,
        .resolution = 1.0 / 1000.0,
        .power = 3.0,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .requiredPermission = "",
        .maxDelay = 500000,
        .flags = SensorFlagBits10::CONTINUOUS_MODE | 0
    },
};

const char* const kQemuSensorName[] = {
    "acceleration",
    "gyroscope",
    "magnetic-field",
    "orientation",
    "temperature",
    "proximity",
    "light",
    "pressure",
    "humidity",
    "magnetic-field-uncalibrated",
    "gyroscope-uncalibrated",
};

constexpr int kSensorsNumber = sizeof(kAllSensors) / sizeof(kAllSensors[0]);

const SensorInfo10* getSensorInfo(const int h) {
    return (h >= 0 && h < kSensorsNumber) ? &kAllSensors[h] : nullptr;
}

struct Sensors20 : ahs20::ISensors {
    Sensors20(unique_fd devFd) : m_qemuSensorsFd(std::move(devFd)) {
        char buffer[64];
        int len = sprintf(buffer, "time:%lld",
                          ::android::elapsedRealtimeNano());

        if (qemud_channel_send(m_qemuSensorsFd.get(), buffer, len) < 0) {
            ALOGE("%s:%d: qemud_channel_send failed", __func__, __LINE__);
            ::abort();
        }

        using namespace std::literals;
        const std::string_view kListSensorsCmd = "list-sensors"sv;

        if (qemud_channel_send(m_qemuSensorsFd.get(),
                               kListSensorsCmd.data(),
                               kListSensorsCmd.size()) < 0) {
            ALOGE("%s:%d: qemud_channel_send failed", __func__, __LINE__);
            ::abort();
        }

        len = qemud_channel_recv(m_qemuSensorsFd.get(), buffer, sizeof(buffer) - 1);
        if (len < 0) {
            ALOGE("%s:%d: qemud_channel_recv failed", __func__, __LINE__);
            ::abort();
        }
        buffer[len] = 0;
        uint32_t availableSensorsMask = 0;
        if (sscanf(buffer, "%u", &availableSensorsMask) != 1) {
            ALOGE("%s:%d: Can't parse qemud response", __func__, __LINE__);
            ::abort();
        }
        m_availableSensorsMask =
            availableSensorsMask & ((1u << kSensorsNumber) - 1);

        if (!::android::base::Socketpair(AF_LOCAL, SOCK_STREAM, 0,
                                         &m_callersFd, &m_sensorThreadFd)) {
            ALOGE("%s:%d: Socketpair failed", __func__, __LINE__);
            ::abort();
        }

        m_sensorThread = std::thread([this]{ qemuSensorListenerThread(); });
    }

    ~Sensors20() {
        disableAllSensors();
        qemuSensorThreadSendCommand(kCMD_QUIT);
        m_sensorThread.join();
    }

    Return<void> getSensorsList(getSensorsList_cb _hidl_cb) override {
        std::vector<SensorInfo10> sensors;

        uint32_t mask = m_availableSensorsMask;
        for (int i = 0; mask; ++i, mask >>= 1) {
            if (mask & 1) {
                sensors.push_back(kAllSensors[i]);
            }
        }

        _hidl_cb(sensors);
        return {};
    }

    Return<Result10> setOperationMode(const OperationMode10 mode) override {
        ALOGE("%s:%d: mode=%s", __func__, __LINE__,
              ((mode == OperationMode10::NORMAL) ? "normal" : "DATA_INJECTION"));

        std::unique_lock<std::mutex> lock(m_sensorsMtx);

        if (m_activeSensorsMask) {
            return Result10::INVALID_OPERATION;
        } else {
            m_opMode = mode;
            return Result10::OK;
        }
    }

    Return<Result10> activate(const int32_t sensorHandle, const bool enabled) override {
        ALOGE("%s:%d: sensorHandle=%d enabled=%d", __func__, __LINE__,
              sensorHandle, enabled);

        std::unique_lock<std::mutex> lock(m_sensorsMtx);

        if (sensorHandle < 0 || sensorHandle >= kSensorsNumber) {
            return Result10::BAD_VALUE;
        }

        uint32_t newActiveMask;
        if (enabled) {
            newActiveMask = m_activeSensorsMask | (1u << sensorHandle);
        } else {
            newActiveMask = m_activeSensorsMask & ~(1u << sensorHandle);
        }
        if (m_activeSensorsMask == newActiveMask) {
            return Result10::OK;
        }

        if (m_opMode == OperationMode10::NORMAL) {
            if (!activateQemuSensorImpl(sensorHandle, enabled)) {
                return Result10::INVALID_OPERATION;
            }
        }

        m_activeSensorsMask = newActiveMask;
        return Result10::OK;
    }

    Return<Result10> initialize(const MQDescriptorSync<Event10>& eventQueueDescriptor,
                                const MQDescriptorSync<uint32_t>& wakeLockDescriptor,
                                const sp<ISensorsCallback20>& sensorsCallback) override {
        (void)sensorsCallback;

        ALOGE("%s:%d: here", __func__, __LINE__);

        std::unique_lock<std::mutex> lock(m_wakelockMtx);


        // TODO

        return Result10::OK;
    }

    Return<Result10> flush(int32_t sensorHandle) override {
        ALOGE("%s:%d: sensorHandle=%d", __func__, __LINE__, sensorHandle);

        std::unique_lock<std::mutex> lock(m_sensorsMtx);

        // TODO

        return Result10::OK;
    }

    Return<Result10> batch(const int32_t sensorHandle,
                           const int64_t samplingPeriodNs,
                           const int64_t maxReportLatencyNs) override {
        (void)maxReportLatencyNs;

        const SensorInfo10* sensor = getSensorInfo(sensorHandle);
        if (sensor) {
            return (sensor->minDelay == samplingPeriodNs)
                ? Result10::OK : Result10::BAD_VALUE;
        } else {
            return Result10::BAD_VALUE;
        }
    }

    Return<Result10> injectSensorData(const Event10& event) override {
        (void)event;

        ALOGE("%s:%d: here", __func__, __LINE__);

        if (m_opMode != OperationMode10::DATA_INJECTION) {
            return Result10::INVALID_OPERATION;
        }

        std::unique_lock<std::mutex> lock(m_sensorsMtx);

        // TODO

        return Result10::OK;
    }

    /// not supported //////////////////////////////////////////////////////////
    Return<void> registerDirectChannel(const SharedMemInfo10& mem,
                                       registerDirectChannel_cb _hidl_cb) override {
        (void)mem;
        _hidl_cb(Result10::INVALID_OPERATION, -1);
        return {};
    }

    Return<Result10> unregisterDirectChannel(int32_t channelHandle) override {
        (void)channelHandle;
        return Result10::INVALID_OPERATION;
    }

    Return<void> configDirectReport(int32_t sensorHandle,
                                    int32_t channelHandle,
                                    RateLevel10 rate,
                                    configDirectReport_cb _hidl_cb) override {
        (void)sensorHandle;
        (void)channelHandle;
        (void)rate;
        _hidl_cb(Result10::INVALID_OPERATION, 0 /* reportToken */);
        return {};
    }

private:
    void qemuSensorListenerThread() {
        ALOGE("%s:%d: here", __func__, __LINE__);

        const unique_fd epollFd(epoll_create1(0));
        if (!epollFd.ok()) {
            ALOGE("%s:%d: epoll_create1 failed", __func__, __LINE__);
            ::abort();
        }

        epollCtlAdd(epollFd.get(), m_qemuSensorsFd.get());
        epollCtlAdd(epollFd.get(), m_sensorThreadFd.get());

        while (true) {
            struct epoll_event events[2];
            const int kTimeoutMs = 60000;
            const int n = TEMP_FAILURE_RETRY(epoll_wait(epollFd.get(),
                                                        events, 2,
                                                        kTimeoutMs));
            if (n < 0) {
                ALOGE("%s:%d: epoll_wait failed with '%s'",
                      __func__, __LINE__, strerror(errno));
                continue;
            }

            for (int i = 0; i < n; ++i) {
                const struct epoll_event* ev = &events[i];
                const int fd = ev->data.fd;
                const int ev_events = ev->events;

                if (fd == m_qemuSensorsFd.get()) {
                    if (ev_events & (EPOLLERR | EPOLLHUP)) {
                        ALOGE("%s:%d: epoll_wait: devFd has an error, ev_events=%x",
                              __func__, __LINE__, ev_events);
                        ::abort();
                    } else if (ev_events & EPOLLIN) {
                        parseQemuSensorEvent(m_qemuSensorsFd.get());
                    }
                } else if (fd == m_sensorThreadFd.get()) {
                    if (ev_events & (EPOLLERR | EPOLLHUP)) {
                        ALOGE("%s:%d: epoll_wait: threadsFd has an error, ev_events=%x",
                              __func__, __LINE__, ev_events);
                        ::abort();
                    } else if (ev_events & EPOLLIN) {
                        const int cmd = qemuSensortThreadRcvCommand(fd);
                        if (cmd == kCMD_QUIT) {
                            return;
                        } else {
                            ALOGE("%s:%d: qemuSensortThreadRcvCommand returned unexpected command, cmd=%d",
                                  __func__, __LINE__, cmd);
                            ::abort();
                        }
                    }
                } else {
                    ALOGE("%s:%d: epoll_wait() returned unexpected fd",
                          __func__, __LINE__);
                }
            }
        }
    }

    void parseQemuSensorEvent(const int fd) {
        char buf[256];
        int len = qemud_channel_recv(fd, buf, sizeof(buf) - 1);
        if (len < 0) {
            ALOGE("%s:%d: qemud_channel_recv failed", __func__, __LINE__);
        }
        buf[len] = 0;
        const char* end = buf + len;

        bool parsed = false;
        Event10 event;
        EventPayload10* payload = &event.u;
        ahs10::Vec3* vec3 = &payload->vec3;
        ahs10::Uncal* uncal = &payload->uncal;

        if (const char* values = testPrefix(buf, end, "acceleration", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &vec3->x, &vec3->y, &vec3->z) == 3) {
                vec3->status = SensorStatus10::ACCURACY_MEDIUM;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleAccelerometer;
                event.sensorType = SensorType10::ACCELEROMETER;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "gyroscope", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &vec3->x, &vec3->y, &vec3->z) == 3) {
                vec3->status = SensorStatus10::ACCURACY_MEDIUM;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleGyroscope;
                event.sensorType = SensorType10::GYROSCOPE;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "gyroscope-uncalibrated", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &uncal->x, &uncal->y, &uncal->z) == 3) {
                uncal->x_bias = 0.0;
                uncal->y_bias = 0.0;
                uncal->z_bias = 0.0;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleGyroscopeFieldUncalibrated;
                event.sensorType = SensorType10::GYROSCOPE_UNCALIBRATED;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "orientation", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &vec3->x, &vec3->y, &vec3->z) == 3) {
                vec3->status = SensorStatus10::ACCURACY_HIGH;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleOrientation;
                event.sensorType = SensorType10::ORIENTATION;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "magnetic", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &vec3->x, &vec3->y, &vec3->z) == 3) {
                vec3->status = SensorStatus10::ACCURACY_HIGH;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleMagneticField;
                event.sensorType = SensorType10::MAGNETIC_FIELD;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "magnetic-uncalibrated", ':')) {
            if (sscanf(values, "%f:%f:%f",
                       &uncal->x, &uncal->y, &uncal->z) == 3) {
                uncal->x_bias = 0.0;
                uncal->y_bias = 0.0;
                uncal->z_bias = 0.0;
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleMagneticFieldUncalibrated;
                event.sensorType = SensorType10::MAGNETIC_FIELD_UNCALIBRATED;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "temperature", ':')) {
            if (sscanf(values, "%f", &payload->scalar) == 1) {
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleAmbientTemperature;
                event.sensorType = SensorType10::AMBIENT_TEMPERATURE;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "proximity", ':')) {
            if (sscanf(values, "%f", &payload->scalar) == 1) {
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleProximity;
                event.sensorType = SensorType10::PROXIMITY;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "light", ':')) {
            if (sscanf(values, "%f", &payload->scalar) == 1) {
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleLight;
                event.sensorType = SensorType10::LIGHT;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "pressure", ':')) {
            if (sscanf(values, "%f", &payload->scalar) == 1) {
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandlePressure;
                event.sensorType = SensorType10::PRESSURE;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "humidity", ':')) {
            if (sscanf(values, "%f", &payload->scalar) == 1) {
                event.timestamp = ::android::elapsedRealtimeNano();
                event.sensorHandle = kSensorHandleRelativeHumidity;
                event.sensorType = SensorType10::RELATIVE_HUMIDITY;
                postSensorEvent(event);
                parsed = true;
            }
        } else if (const char* values = testPrefix(buf, end, "guest-sync", ':')) {
            parsed = true;  // TODO
        } else if (const char* values = testPrefix(buf, end, "sync", ':')) {
            parsed = true;  // TODO
        }

        if (!parsed) {
            ALOGW("%s:%d: don't know how to parse '%s'", __func__, __LINE__, buf);
        }
    }

    void postSensorEvent(const Event10& event) {
        const bool isWakeupSensor =
            kAllSensors[event.sensorHandle].flags &
            static_cast<uint32_t>(SensorFlagBits10::WAKE_UP)

        std::lock_guard<std::mutex> lock(m_wakelockMtx);

        if (m_eventQueue->write(&event, 1)) {
            m_eventQueueFlag->wake(static_cast<uint32_t>(EventQueueFlagBits10::READ_AND_PROCESS));
            if (isWakeupSensor) {
                updateWakeLock(1, 0);
            }
        }
    }

    void updateWakeLock(const int eventsWritten, const int eventsHandled) {
    }

    bool activateQemuSensorImpl(const int sensorHandle, const bool enabled) {
        char buffer[64];
        int len = snprintf(buffer, sizeof(buffer),
                           "set:%s:%d",
                           kQemuSensorName[sensorHandle],
                           (enabled ? 1 : 0));

        if (qemud_channel_send(m_qemuSensorsFd.get(), buffer, len) < 0) {
            ALOGE("%s:%d: qemud_channel_send failed", __func__, __LINE__);
            return false;
        } else {
            return true;
        }
    }

    bool disableAllSensors() {
        if (m_opMode == OperationMode10::NORMAL) {
            uint32_t mask = m_activeSensorsMask;
            for (int i = 0; mask; ++i, mask >>= 1) {
                if (mask & 1) {
                    if (!activateQemuSensorImpl(i, false)) {
                        return false;
                    }
                }
            }
        }

        m_activeSensorsMask = 0;
        return true;
    }

    static int qemuSensortThreadRcvCommand(const int fd) {
        char buf;
        if (TEMP_FAILURE_RETRY(read(fd, &buf, 1)) == 1) {
            return buf;
        } else {
            return -1;
        }
    }

    bool qemuSensorThreadSendCommand(const char cmd) const {
        return TEMP_FAILURE_RETRY(write(m_callersFd.get(), &cmd, 1)) == 1;
    }

    // set in ctor, never change
    const unique_fd     m_qemuSensorsFd;
    uint32_t            m_availableSensorsMask = 0;
    // a pair of connected sockets to talk to the worker thread
    unique_fd           m_callersFd;        // a caller writes here
    unique_fd           m_sensorThreadFd;   // the worker thread listens from here
    std::thread         m_sensorThread;

    // changed by API
    uint32_t            m_activeSensorsMask = 0;
    OperationMode10     m_opMode = OperationMode10::NORMAL;
    mutable std::mutex  m_sensorsMtx;

    // wakelock related
    int                 m_outstandingWakeUpEvents = 0;
    std::thread         m_wakelockThread;
    mutable std::mutex  m_wakelockMtx;
};

}  // namespace

int main(int /* argc */, char* /* argv */ []) {
    unique_fd qemuSensors(qemud_channel_open("sensors"));
    if (!qemuSensors.ok()) {
        ALOGE("Cound not open the 'sensors' qemud channel");
        return 1;
    }

    sp<Sensors20> sensors(new Sensors20(std::move(qemuSensors)));
    ::android::hardware::configureRpcThreadpool(1, true);

    auto serviceRegistrar = ::android::hardware::LazyServiceRegistrar::getInstance();

    CHECK_EQ(serviceRegistrar.registerService(sensors), ::android::OK)
        << "Failed to register sensors HAL";

    ::android::hardware::joinRpcThreadpool();
}
