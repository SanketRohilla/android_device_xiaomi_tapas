/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.vibrator-service.tapas"

#include "Vibrator.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include <chrono>
#include <string>

namespace aidl {
namespace android {
namespace hardware {
namespace vibrator {

namespace {

constexpr const char* kVibratorBrightnessPath = "/sys/class/leds/vibrator/brightness";
constexpr int kVibratorOnLevel = 100;
constexpr int kVibratorOffLevel = 0;

int32_t effectDurationMs(Effect effect) {
    switch (effect) {
        case Effect::TICK:
        case Effect::TEXTURE_TICK:
            return 10;
        case Effect::POP:
            return 15;
        case Effect::CLICK:
            return 20;
        case Effect::THUD:
            return 25;
        case Effect::DOUBLE_CLICK:
        case Effect::HEAVY_CLICK:
            return 35;
        default:
            return 0;
    }
}

}  // namespace

Vibrator::Vibrator() : mWorker(&Vibrator::workerLoop, this) {}

Vibrator::~Vibrator() {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mShutdown = true;
        mActive = false;
        ++mGeneration;
        mCallback.reset();
    }
    mCv.notify_all();
    if (mWorker.joinable()) {
        mWorker.join();
    }
    writeBrightness(kVibratorOffLevel);
}

bool Vibrator::writeBrightness(int value) {
    if (!::android::base::WriteStringToFile(std::to_string(value), kVibratorBrightnessPath)) {
        PLOG(ERROR) << "Failed to write " << value << " to " << kVibratorBrightnessPath;
        return false;
    }
    return true;
}

void Vibrator::triggerLocked(int32_t timeoutMs,
                             const std::shared_ptr<IVibratorCallback>& callback,
                             std::unique_lock<std::mutex>& lock) {
    mPendingDurationMs = timeoutMs;
    mCallback = callback;
    mActive = true;
    ++mGeneration;
    writeBrightness(kVibratorOnLevel);
    lock.unlock();
    mCv.notify_one();
}

void Vibrator::workerLoop() {
    std::unique_lock<std::mutex> lock(mMutex);
    while (!mShutdown) {
        mCv.wait(lock, [this] { return mShutdown || mActive; });
        if (mShutdown) {
            break;
        }

        const uint64_t myGen = mGeneration;
        const int32_t durationMs = mPendingDurationMs;
        std::shared_ptr<IVibratorCallback> cb = mCallback;

        const bool cancelled = mCv.wait_for(
                lock, std::chrono::milliseconds(durationMs),
                [this, myGen] { return mShutdown || mGeneration != myGen; });

        if (!cancelled && mGeneration == myGen) {
            writeBrightness(kVibratorOffLevel);
            mActive = false;
            mCallback.reset();
            if (cb != nullptr) {
                lock.unlock();
                cb->onComplete();
                lock.lock();
            }
        }
    }
}

ndk::ScopedAStatus Vibrator::getCapabilities(int32_t* _aidl_return) {
    *_aidl_return = 0;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::off() {
    std::lock_guard<std::mutex> lock(mMutex);
    mActive = false;
    ++mGeneration;
    mCallback.reset();
    const bool ok = writeBrightness(kVibratorOffLevel);
    mCv.notify_one();
    return ok ? ndk::ScopedAStatus::ok()
              : ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
}

ndk::ScopedAStatus Vibrator::on(int32_t timeoutMs,
                               const std::shared_ptr<IVibratorCallback>& callback) {
    if (timeoutMs <= 0) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    std::unique_lock<std::mutex> lock(mMutex);
    triggerLocked(timeoutMs, callback, lock);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::perform(Effect effect, EffectStrength /* strength */,
                                    const std::shared_ptr<IVibratorCallback>& callback,
                                    int32_t* _aidl_return) {
    const int32_t durationMs = effectDurationMs(effect);
    if (durationMs <= 0) {
        *_aidl_return = 0;
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    std::unique_lock<std::mutex> lock(mMutex);
    triggerLocked(durationMs, callback, lock);
    *_aidl_return = durationMs;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getSupportedEffects(std::vector<Effect>* _aidl_return) {
    *_aidl_return = {
            Effect::CLICK,       Effect::DOUBLE_CLICK, Effect::TICK,
            Effect::THUD,        Effect::POP,          Effect::HEAVY_CLICK,
            Effect::TEXTURE_TICK,
    };
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::setAmplitude(float /* amplitude */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::setExternalControl(bool /* enabled */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getCompositionDelayMax(int32_t* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getCompositionSizeMax(int32_t* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getSupportedPrimitives(
        std::vector<CompositePrimitive>* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getPrimitiveDuration(CompositePrimitive /* primitive */,
                                                  int32_t* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::compose(const std::vector<CompositeEffect>& /* composite */,
                                     const std::shared_ptr<IVibratorCallback>& /* callback */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getSupportedAlwaysOnEffects(
        std::vector<Effect>* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::alwaysOnEnable(int32_t /* id */, Effect /* effect */,
                                            EffectStrength /* strength */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::alwaysOnDisable(int32_t /* id */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getResonantFrequency(float* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getQFactor(float* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getFrequencyResolution(float* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getFrequencyMinimum(float* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getBandwidthAmplitudeMap(
        std::vector<float>* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getPwlePrimitiveDurationMax(int32_t* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getPwleCompositionSizeMax(int32_t* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getSupportedBraking(std::vector<Braking>* /* _aidl_return */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::composePwle(
        const std::vector<PrimitivePwle>& /* composite */,
        const std::shared_ptr<IVibratorCallback>& /* callback */) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

}  // namespace vibrator
}  // namespace hardware
}  // namespace android
}  // namespace aidl
