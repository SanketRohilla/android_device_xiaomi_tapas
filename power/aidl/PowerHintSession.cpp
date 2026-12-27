/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.power-service.tapas"

#include "PowerHintSession.h"
#include "Power.h"

#include <algorithm>
#include <utility>

namespace aidl::android::hardware::power::impl::tapas {

using ndk::ScopedAStatus;

PowerHintSession::PowerHintSession(Power* power, uint64_t sessionId, int32_t /* tgid */,
                                   int32_t /* uid */, std::vector<int32_t> threadIds,
                                   int64_t durationNanos)
    : mPower(power),
      mSessionId(sessionId),
      mThreadIds(std::move(threadIds)),
      mTargetNanos(durationNanos) {}

PowerHintSession::~PowerHintSession() {
    if (mPower) {
        mPower->removeSession(mSessionId);
    }
}

ScopedAStatus PowerHintSession::updateTargetWorkDuration(int64_t targetDurationNanos) {
    if (targetDurationNanos <= 0) {
        return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    std::lock_guard<std::mutex> lock(mLock);
    mTargetNanos = targetDurationNanos;
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::reportActualWorkDuration(
        const std::vector<WorkDuration>& durations) {
    if (durations.empty()) {
        return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    std::lock_guard<std::mutex> lock(mLock);
    if (mClosed || mPaused) {
        return ScopedAStatus::ok();
    }

    const int64_t actual = durations.back().durationNanos;
    if (actual <= 0 || mTargetNanos <= 0) {
        return ScopedAStatus::ok();
    }

    bool triggerBoost = false;
    bool heavySpike = false;
    if (actual > mTargetNanos) {
        const int64_t overrunPct = ((actual - mTargetNanos) * 100) / mTargetNanos;
        heavySpike = (overrunPct >= 25);
        int32_t step = heavySpike ? 20 : 12;
        mCurrentUclamp = std::min(mCurrentUclamp + step, mPowerEfficiency ? 25 : 60);
        triggerBoost = !mPowerEfficiency;
    } else if (actual < (mTargetNanos * 75) / 100) {
        mCurrentUclamp = std::max(0, mCurrentUclamp - 4);
    }

    if (mPower) {
        mPower->updateSessionVote(mSessionId, mCurrentUclamp);
        if (triggerBoost) {
            mPower->notifyRenderFrame(heavySpike);
        }
    }
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::pause() {
    std::lock_guard<std::mutex> lock(mLock);
    mPaused = true;
    mCurrentUclamp = 0;
    if (mPower) {
        mPower->updateSessionVote(mSessionId, 0);
    }
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::resume() {
    std::lock_guard<std::mutex> lock(mLock);
    mPaused = false;
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::close() {
    {
        std::lock_guard<std::mutex> lock(mLock);
        mClosed = true;
        mCurrentUclamp = 0;
    }
    if (mPower) {
        mPower->removeSession(mSessionId);
        mPower = nullptr;
    }
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::sendHint(SessionHint hint) {
    std::lock_guard<std::mutex> lock(mLock);
    if (mClosed || mPaused) {
        return ScopedAStatus::ok();
    }
    bool boost = false;
    bool spike = false;
    switch (hint) {
        case SessionHint::CPU_LOAD_UP:
        case SessionHint::GPU_LOAD_UP:
            mCurrentUclamp = std::min(mCurrentUclamp + 18, 55);
            boost = !mPowerEfficiency;
            break;
        case SessionHint::CPU_LOAD_SPIKE:
        case SessionHint::GPU_LOAD_SPIKE:
            mCurrentUclamp = std::max(mCurrentUclamp, 60);
            boost = true;
            spike = true;
            break;
        case SessionHint::CPU_LOAD_DOWN:
        case SessionHint::GPU_LOAD_DOWN:
            mCurrentUclamp = std::max(0, mCurrentUclamp - 12);
            break;
        case SessionHint::CPU_LOAD_RESET:
        case SessionHint::GPU_LOAD_RESET:
            mCurrentUclamp = 0;
            break;
        case SessionHint::CPU_LOAD_RESUME:
            mCurrentUclamp = std::max(mCurrentUclamp, 25);
            boost = !mPowerEfficiency;
            break;
        default:
            break;
    }
    if (mPower) {
        mPower->updateSessionVote(mSessionId, mCurrentUclamp);
        if (boost) {
            mPower->notifyRenderFrame(spike);
        }
    }
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::setThreads(const std::vector<int32_t>& threadIds) {
    if (threadIds.empty()) {
        return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    std::lock_guard<std::mutex> lock(mLock);
    mThreadIds = threadIds;
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::setMode(SessionMode mode, bool enabled) {
    std::lock_guard<std::mutex> lock(mLock);
    if (mode == SessionMode::POWER_EFFICIENCY) {
        mPowerEfficiency = enabled;
        if (enabled && mCurrentUclamp > 25) {
            mCurrentUclamp = 25;
            if (mPower) {
                mPower->updateSessionVote(mSessionId, mCurrentUclamp);
            }
        }
    }
    return ScopedAStatus::ok();
}

ScopedAStatus PowerHintSession::getSessionConfig(SessionConfig* _aidl_return) {
    if (_aidl_return) {
        _aidl_return->id = static_cast<int64_t>(mSessionId);
    }
    return ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::power::impl::tapas
