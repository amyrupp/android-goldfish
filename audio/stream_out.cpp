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
#include <fmq/EventFlag.h>
#include <fmq/MessageQueue.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>
#include <math.h>
#include "stream_out.h"
#include "talsa.h"
#include "deleters.h"
#include "util.h"

namespace android {
namespace hardware {
namespace audio {
namespace V6_0 {
namespace implementation {

using ::android::hardware::Void;
using namespace ::android::hardware::audio::common::V6_0;
using namespace ::android::hardware::audio::V6_0;

namespace {

struct WriteThread : public IOThread {
    typedef MessageQueue<IStreamOut::WriteCommand, kSynchronizedReadWrite> CommandMQ;
    typedef MessageQueue<IStreamOut::WriteStatus, kSynchronizedReadWrite> StatusMQ;
    typedef MessageQueue<uint8_t, kSynchronizedReadWrite> DataMQ;

    WriteThread(const unsigned nChannels,
                const size_t sampleRateHz,
                const size_t frameCount,
                const size_t mqBufferSize)
            : mNChannels(nChannels)
            , mSampleRateHz(sampleRateHz)
            , mFrameCount(frameCount)
            , mCommandMQ(1)
            , mStatusMQ(1)
            , mDataMQ(mqBufferSize, true /* EventFlag */) {
        if (!mCommandMQ.isValid()) {
            ALOGE("WriteThread: mCommandMQ is invalid");
            return;
        }
        if (!mDataMQ.isValid()) {
            ALOGE("WriteThread: mDataMQ is invalid");
            return;
        }
        if (!mStatusMQ.isValid()) {
            ALOGE("WriteThread: mDataMQ is invalid");
            return;
        }

        status_t status;

        EventFlag* rawEfGroup = nullptr;
        status = EventFlag::createEventFlag(mDataMQ.getEventFlagWord(), &rawEfGroup);
        if (status != OK || !rawEfGroup) {
            ALOGE("WriteThread: rawEfGroup is invalid");
            return;
        } else {
            mEfGroup.reset(rawEfGroup);
        }

        status = run("writer", PRIORITY_URGENT_AUDIO);
        if (status != OK) {
            ALOGW("WriteThread: failed to start the thread: %s", strerror(-status));
        }
    }

    ~WriteThread() {
        requestExit();
        LOG_ALWAYS_FATAL_IF(join() != OK);
    }

    EventFlag *getEventFlag() override {
        return mEfGroup.get();
    }

    bool threadLoop() override {
        while (!exitPending()) {
            uint32_t efState = 0;
            mEfGroup->wait(MessageQueueFlagBits::NOT_EMPTY | STAND_BY_REQUEST | EXIT_REQUEST,
                           &efState);
            if (efState & EXIT_REQUEST) {
                return false;
            }

            if (efState & STAND_BY_REQUEST) {
                mPcm.reset();
                mBuffer.reset();
            }

            if (efState & (MessageQueueFlagBits::NOT_EMPTY | 0)) {
                if (!mPcm) {
                    mBuffer.reset(new uint8_t[mDataMQ.getQuantumCount()]);
                    LOG_ALWAYS_FATAL_IF(!mBuffer);

                    mPcm = talsa::pcmOpen(
                        talsa::kPcmCard, talsa::kPcmDevice,
                        mNChannels, mSampleRateHz, mFrameCount,
                        true /* isOut */);
                    LOG_ALWAYS_FATAL_IF(!mPcm);

                    mPos.reset();
                }

                processCommand();
            }
        }

        return false;   // do not restart threadLoop
    }

    void processCommand() {
        IStreamOut::WriteCommand wCommand;

        if (!mCommandMQ.read(&wCommand)) {
            return;  // Nothing to do.
        }

        IStreamOut::WriteStatus wStatus;
        switch (wCommand) {
            case IStreamOut::WriteCommand::WRITE:
                wStatus = doWrite();
                break;

            case IStreamOut::WriteCommand::GET_PRESENTATION_POSITION:
                wStatus = doGetPresentationPosition();
                break;

            case IStreamOut::WriteCommand::GET_LATENCY:
                wStatus = doGetLatency();
                break;

            default:
                ALOGE("Unknown write thread command code %d", wCommand);
                wStatus.retval = Result::NOT_SUPPORTED;
                break;
        }

        wStatus.replyTo = wCommand;

        if (!mStatusMQ.write(&wStatus)) {
            ALOGE("status message queue write failed");
        }

        mEfGroup->wake(MessageQueueFlagBits::NOT_FULL | 0);
    }

    IStreamOut::WriteStatus doWrite() {
        IStreamOut::WriteStatus status;

        const size_t availToRead = mDataMQ.availableToRead();
        if (mDataMQ.read(&mBuffer[0], availToRead)) {
            status.retval = doWriteImpl(&mBuffer[0], availToRead, status.reply.written);
        } else {
            ALOGW("WriteThread::%s:%d mDataMQ.read failed", __func__, __LINE__);
            status.retval = Result::OK;
        }

        return status;
    }

    IStreamOut::WriteStatus doGetPresentationPosition() {
        IStreamOut::WriteStatus status;

        status.retval = doGetPresentationPositionImpl(
            status.reply.presentationPosition.frames,
            status.reply.presentationPosition.timeStamp);

        return status;
    }

    IStreamOut::WriteStatus doGetLatency() {
        IStreamOut::WriteStatus status;

        status.retval = Result::OK;
        status.reply.latencyMs = 15;

        return status;
    }

    Result doWriteImpl(const uint8_t *const data,
                       const size_t toWrite,
                       uint64_t &written) {
        const int res = pcm_write(mPcm.get(), data, toWrite);
        if (res) {
            ALOGW("WriteThread::%s:%d pcm_write failed with %s",
                  __func__, __LINE__, strerror(-res));
        }

        written = toWrite;
        return Result::OK;
    }

    Result doGetPresentationPositionImpl(uint64_t &frames, TimeSpec &tm) {
        mPos.now(mSampleRateHz, frames, tm);
        return Result::OK;
    }

    const unsigned mNChannels;
    const size_t mSampleRateHz;
    const size_t mFrameCount;
    CommandMQ mCommandMQ;
    StatusMQ mStatusMQ;
    DataMQ mDataMQ;
    std::unique_ptr<EventFlag, deleters::forEventFlag> mEfGroup;
    std::unique_ptr<uint8_t[]> mBuffer;
    talsa::PcmPtr mPcm;
    util::StreamPosition mPos;
};

} // namespace

StreamOut::StreamOut(int32_t ioHandle,
                     const DeviceAddress& device,
                     const AudioConfig& config,
                     hidl_bitfield<AudioOutputFlag> flags,
                     const SourceMetadata& sourceMetadata)
    : mBase(ioHandle, device, config, flags)
    , mSourceMetadata(sourceMetadata) {
}

Return<uint64_t> StreamOut::getFrameSize() {
    return mBase.getFrameSize();
}

Return<uint64_t> StreamOut::getFrameCount() {
    return mBase.getFrameCount();
}

Return<uint64_t> StreamOut::getBufferSize() {
    return mBase.getBufferSize();
}

Return<uint32_t> StreamOut::getSampleRate() {
    return mBase.getSampleRate();
}

Return<void> StreamOut::getSupportedSampleRates(AudioFormat format,
                                               getSupportedSampleRates_cb _hidl_cb) {
    (void)format;
    mBase.getSupportedSampleRates(format, _hidl_cb);
    return Void();
}

Return<Result> StreamOut::setSampleRate(uint32_t sampleRateHz) {
    ALOGE("rkir555 StreamOut::%s:%d sampleRateHz=%u", __func__, __LINE__, sampleRateHz);
    return mBase.setSampleRate(sampleRateHz);
}

Return<hidl_bitfield<AudioChannelMask>> StreamOut::getChannelMask() {
    return mBase.getChannelMask();
}

Return<void> StreamOut::getSupportedChannelMasks(AudioFormat format,
                                                 IStream::getSupportedChannelMasks_cb _hidl_cb) {
    (void)format;
    _hidl_cb(Result::OK,
             {util::kSupportedOutChannelMask.begin(),
              util::kSupportedOutChannelMask.end()});
    return Void();
}

Return<Result> StreamOut::setChannelMask(hidl_bitfield<AudioChannelMask> mask) {
    ALOGE("rkir555 StreamOut::%s:%d mask=%u", __func__, __LINE__, uint32_t(mask));
    return mBase.setChannelMask(mask);
}

Return<AudioFormat> StreamOut::getFormat() {
    return mBase.getFormat();
}

Return<void> StreamOut::getSupportedFormats(getSupportedFormats_cb _hidl_cb) {
    mBase.getSupportedFormats(_hidl_cb);
    return Void();
}

Return<Result> StreamOut::setFormat(AudioFormat format) {
    ALOGE("rkir555 StreamOut::%s:%d format=%d", __func__, __LINE__, int(format));
    return mBase.setFormat(format);
}

Return<void> StreamOut::getAudioProperties(getAudioProperties_cb _hidl_cb) {
    mBase.getAudioProperties(_hidl_cb);
    return Void();
}

Return<Result> StreamOut::addEffect(uint64_t effectId) {
    (void)effectId;
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::removeEffect(uint64_t effectId) {
    (void)effectId;
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::standby() {
    return (mWriteThread && mWriteThread->standby()) ? Result::OK : Result::INVALID_STATE;
}

Return<void> StreamOut::getDevices(getDevices_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    mBase.getDevices(_hidl_cb);
    return Void();
}

Return<Result> StreamOut::setDevices(const hidl_vec<DeviceAddress>& devices) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return mBase.setDevices(devices);
}

Return<void> StreamOut::getParameters(const hidl_vec<ParameterValue>& context,
                                      const hidl_vec<hidl_string>& keys,
                                      getParameters_cb _hidl_cb) {
    (void)context;
    (void)keys;
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::OK, {});
    return Void();
}

Return<Result> StreamOut::setParameters(const hidl_vec<ParameterValue>& context,
                                        const hidl_vec<ParameterValue>& parameters) {
    (void)context;
    (void)parameters;
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::OK;
}

Return<Result> StreamOut::setHwAvSync(uint32_t hwAvSync) {
    ALOGE("rkir555 StreamOut::%s:%d hwAvSync=%u", __func__, __LINE__, hwAvSync);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::close() {
    mWriteThread.reset();
    return Result::OK;
}

Return<Result> StreamOut::start() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::stop() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamOut::createMmapBuffer(int32_t minSizeFrames,
                                        createMmapBuffer_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d minSizeFrames=%d", __func__, __LINE__, minSizeFrames);
    _hidl_cb(Result::NOT_SUPPORTED, {});
    return Void();
}

Return<void> StreamOut::getMmapPosition(getMmapPosition_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, {});
    return Void();
}

Return<uint32_t> StreamOut::getLatency() {
    return mBase.getFrameCount() * 1000 / mBase.getSampleRate();
}

Return<Result> StreamOut::setVolume(float left, float right) {
    (void)left;
    (void)right;
    return Result::NOT_SUPPORTED;   // N/A
}

Return<void> StreamOut::updateSourceMetadata(const SourceMetadata& sourceMetadata) {
    (void)sourceMetadata;
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Void();
}

Return<void> StreamOut::prepareForWriting(uint32_t frameSize,
                                          uint32_t framesCount,
                                          prepareForWriting_cb _hidl_cb) {
    if (mWriteThread) {  // INVALID_STATE if the method was already called.
        _hidl_cb(Result::INVALID_STATE, {}, {}, {}, {});
        return Void();
    }

    auto t = std::make_unique<WriteThread>(util::countChannels(mBase.getChannelMask()),
                                           mBase.getSampleRate(),
                                           mBase.getFrameCount(),
                                           frameSize * framesCount);

    if (t->isRunning()) {
        _hidl_cb(Result::OK,
                 *(t->mCommandMQ.getDesc()),
                 *(t->mDataMQ.getDesc()),
                 *(t->mStatusMQ.getDesc()),
                 {.pid = getpid(), .tid = t->getTid()});

        mWriteThread = std::move(t);
    } else {
        _hidl_cb(Result::INVALID_ARGUMENTS, {}, {}, {}, {});
    }

    return Void();
}

Return<void> StreamOut::getRenderPosition(getRenderPosition_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, 0);
    return Void();
}

Return<void> StreamOut::getNextWriteTimestamp(getNextWriteTimestamp_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, 0);
    return Void();
}

Return<Result> StreamOut::setCallback(const sp<IStreamOutCallback>& callback) {
    (void)callback;
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::clearCallback() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamOut::supportsPauseAndResume(supportsPauseAndResume_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(false, false);
    return Void();
}

Return<Result> StreamOut::pause() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::resume() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<bool> StreamOut::supportsDrain() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return false;
}

Return<Result> StreamOut::drain(AudioDrain type) {
    ALOGE("rkir555 StreamOut::%s:%d type=%d", __func__, __LINE__, int(type));
    return Result::NOT_SUPPORTED;
}

Return<Result> StreamOut::flush() {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    return Result::NOT_SUPPORTED;
}

Return<void> StreamOut::getPresentationPosition(getPresentationPosition_cb _hidl_cb) {
    ALOGE("rkir555 StreamOut::%s:%d", __func__, __LINE__);
    _hidl_cb(Result::NOT_SUPPORTED, {}, {});
    return Void();
}

Return<Result> StreamOut::selectPresentation(int32_t presentationId,
                                             int32_t programId) {
    (void)presentationId;
    (void)programId;
    ALOGE("rkir555 StreamOut::%s:%d presentationId=%d programId=%d", __func__, __LINE__, presentationId, programId);
    return Result::NOT_SUPPORTED;
}

}  // namespace implementation
}  // namespace V6_0
}  // namespace audio
}  // namespace hardware
}  // namespace android
