/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/power/BnPower.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

namespace aidl::android::hardware::power::impl::tapas {

class PowerHintSession;

class Power : public BnPower {
  public:
    Power();
    ~Power() override;

    ndk::ScopedAStatus setMode(Mode type, bool enabled) override;
    ndk::ScopedAStatus isModeSupported(Mode type, bool* _aidl_return) override;
    ndk::ScopedAStatus setBoost(Boost type, int32_t durationMs) override;
    ndk::ScopedAStatus isBoostSupported(Boost type, bool* _aidl_return) override;
    ndk::ScopedAStatus createHintSession(
            int32_t tgid, int32_t uid, const std::vector<int32_t>& threadIds,
            int64_t durationNanos,
            std::shared_ptr<IPowerHintSession>* _aidl_return) override;
    ndk::ScopedAStatus createHintSessionWithConfig(
            int32_t tgid, int32_t uid, const std::vector<int32_t>& threadIds,
            int64_t durationNanos, SessionTag tag, SessionConfig* config,
            std::shared_ptr<IPowerHintSession>* _aidl_return) override;
    ndk::ScopedAStatus getHintSessionPreferredRate(int64_t* outNanoseconds) override;
    ndk::ScopedAStatus getSessionChannel(int32_t tgid, int32_t uid,
                                         ChannelConfig* _aidl_return) override;
    ndk::ScopedAStatus closeSessionChannel(int32_t tgid, int32_t uid) override;
    ndk::ScopedAStatus getSupportInfo(SupportInfo* _aidl_return) override;
    ndk::ScopedAStatus getCpuHeadroom(const CpuHeadroomParams& params,
                                      CpuHeadroomResult* _aidl_return) override;
    ndk::ScopedAStatus getGpuHeadroom(const GpuHeadroomParams& params,
                                      GpuHeadroomResult* _aidl_return) override;
    ndk::ScopedAStatus sendCompositionData(
            const std::vector<CompositionData>& data) override;
    ndk::ScopedAStatus sendCompositionUpdate(
            const CompositionUpdate& update) override;
    ndk::ScopedAStatus setNodeCeiling(const std::string& nodePath, int64_t maxCeiling,
                                      int64_t minFloor) override;
    ndk::ScopedAStatus clearNodeCeiling(const std::string& nodePath) override;

    void updateSessionVote(uint64_t sessionId, int32_t uclampMin);
    void removeSession(uint64_t sessionId);
    void notifyRenderFrame(bool spike = false);

  private:
    struct SysfsCache {
        int policy0Min = -1;
        int policy0Max = -1;
        int policy4Min = -1;
        int policy4Max = -1;
        int uclampMin = -1;
        int latencySensitive = -1;
        int waltBoost = -1;
        int64_t gpuMin = -1;
        int64_t ddrMin = -1;
        bool idleSynced = false;
    };

    struct SessionVote {
        int32_t uclamp = 0;
        std::chrono::steady_clock::time_point expiry{};
    };

    void workerLoop();
    void applyPolicyLocked();
    static bool writeNode(const char* path, const std::string& val);

    std::mutex mLock;
    std::condition_variable mCv;
    bool mStop = false;
    std::thread mWorker;

    bool mLowPower = false;
    bool mSustained = false;
    bool mFixedPerf = false;
    bool mLaunch = false;
    bool mExpensiveRendering = false;
    bool mInteractive = true;
    bool mGame = false;

    std::chrono::steady_clock::time_point mInteractionExpiry{};
    std::chrono::steady_clock::time_point mDisplayImminentExpiry{};
    std::chrono::steady_clock::time_point mLaunchExpiry{};
    std::chrono::steady_clock::time_point mAudioCameraExpiry{};

    uint64_t mNextSessionId = 1;
    std::unordered_map<uint64_t, SessionVote> mSessionUclamp;

    SysfsCache mLast;
};

}  // namespace aidl::android::hardware::power::impl::tapas
