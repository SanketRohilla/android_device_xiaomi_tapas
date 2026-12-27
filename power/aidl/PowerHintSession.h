/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/power/BnPowerHintSession.h>

#include <cstdint>
#include <mutex>
#include <vector>

namespace aidl::android::hardware::power::impl::tapas {

class Power;

class PowerHintSession : public BnPowerHintSession {
  public:
    PowerHintSession(Power* power, uint64_t sessionId, int32_t tgid, int32_t uid,
                     std::vector<int32_t> threadIds, int64_t durationNanos);
    ~PowerHintSession() override;

    ndk::ScopedAStatus updateTargetWorkDuration(int64_t targetDurationNanos) override;
    ndk::ScopedAStatus reportActualWorkDuration(
            const std::vector<WorkDuration>& durations) override;
    ndk::ScopedAStatus pause() override;
    ndk::ScopedAStatus resume() override;
    ndk::ScopedAStatus close() override;
    ndk::ScopedAStatus sendHint(SessionHint hint) override;
    ndk::ScopedAStatus setThreads(const std::vector<int32_t>& threadIds) override;
    ndk::ScopedAStatus setMode(SessionMode mode, bool enabled) override;
    ndk::ScopedAStatus getSessionConfig(SessionConfig* _aidl_return) override;

  private:
    Power* mPower;
    uint64_t mSessionId;
    std::mutex mLock;
    std::vector<int32_t> mThreadIds;
    int64_t mTargetNanos;
    int32_t mCurrentUclamp = 0;
    bool mPaused = false;
    bool mClosed = false;
    bool mPowerEfficiency = false;
};

}  // namespace aidl::android::hardware::power::impl::tapas
