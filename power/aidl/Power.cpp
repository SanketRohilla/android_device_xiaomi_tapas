/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.power-service.tapas"

#include "Power.h"
#include "PowerHintSession.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include <algorithm>
#include <string>

namespace aidl::android::hardware::power::impl::tapas {

using ndk::ScopedAStatus;

namespace {

constexpr const char* kPolicy0MinPath = "/sys/devices/system/cpu/cpufreq/policy0/scaling_min_freq";
constexpr const char* kPolicy0MaxPath = "/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq";
constexpr const char* kPolicy4MinPath = "/sys/devices/system/cpu/cpufreq/policy4/scaling_min_freq";
constexpr const char* kPolicy4MaxPath = "/sys/devices/system/cpu/cpufreq/policy4/scaling_max_freq";
constexpr const char* kUclampMinPath = "/dev/cpuctl/top-app/cpu.uclamp.min";
constexpr const char* kLatencySensPath = "/dev/cpuctl/top-app/cpu.uclamp.latency_sensitive";
constexpr const char* kWaltBoostPath = "/proc/sys/walt/sched_boost";
constexpr const char* kGpuMinFreqPath = "/sys/class/kgsl/kgsl-3d0/devfreq/min_freq";
constexpr const char* kDdrBwmonMinPath =
        "/sys/devices/system/cpu/bus_dcvs/DDR/1b8e300.qcom,bwmon-ddr/min_freq";

// Verified SM6225 OPPs for 120Hz UI smoothness with low idle floor
constexpr int kLittleMinIdle = 300000;
constexpr int kLittleMinInteract = 1516800;
constexpr int kLittleMinRender = 1516800;
constexpr int kLittleMinLaunch = 1804800;
constexpr int kLittleMinFixed = 1804800;
constexpr int kLittleMaxDefault = 1900800;
constexpr int kLittleMaxLowPower = 1516800;

constexpr int kBigMinIdle = 300000;
constexpr int kBigMinInteract = 2208000;
constexpr int kBigMinRender = 2400000;
constexpr int kBigMinLaunch = 2592000;
constexpr int kBigMinFixed = 2400000;
constexpr int kBigMaxDefault = 2803200;
constexpr int kBigMaxLowPower = 1766400;
constexpr int kBigMaxSustained = 2208000;

constexpr int64_t kGpuMinIdle = 320000000;
constexpr int64_t kGpuMinInteract = 600000000;
constexpr int64_t kGpuMinRender = 785000000;
constexpr int64_t kGpuMinLaunch = 785000000;

constexpr int64_t kDdrMinIdle = 200000;
constexpr int64_t kDdrMinInteract = 1017000;
constexpr int64_t kDdrMinRender = 1555000;
constexpr int64_t kDdrMinLaunch = 1804000;

constexpr int kDefaultInteractionMs = 800;
constexpr int kMaxBoostMs = 3000;
constexpr int kLaunchWatchdogMs = 2000;
constexpr int kSessionVoteTtlMs = 500;

}  // namespace

Power::Power() {
    mWorker = std::thread(&Power::workerLoop, this);
    std::lock_guard<std::mutex> lock(mLock);
    applyPolicyLocked();
}

Power::~Power() {
    {
        std::lock_guard<std::mutex> lock(mLock);
        mStop = true;
    }
    mCv.notify_all();
    if (mWorker.joinable()) {
        mWorker.join();
    }
}

bool Power::writeNode(const char* path, const std::string& val) {
    if (!::android::base::WriteStringToFile(val, path)) {
        PLOG(WARNING) << "Failed writing  << val <<  to " << path;
        return false;
    }
    return true;
}

void Power::workerLoop() {
    std::unique_lock<std::mutex> lock(mLock);
    while (!mStop) {
        auto now = std::chrono::steady_clock::now();
        auto nextWake = now + std::chrono::hours(24);
        bool hasExpiry = false;

        auto consider = [&](std::chrono::steady_clock::time_point& tp, bool* flag = nullptr) {
            if (tp != std::chrono::steady_clock::time_point{}) {
                if (tp <= now) {
                    tp = std::chrono::steady_clock::time_point{};
                    if (flag) *flag = false;
                } else if (!hasExpiry || tp < nextWake) {
                    nextWake = tp;
                    hasExpiry = true;
                }
            }
        };

        consider(mInteractionExpiry);
        consider(mDisplayImminentExpiry);
        consider(mAudioCameraExpiry);
        consider(mLaunchExpiry, &mLaunch);

        for (auto it = mSessionUclamp.begin(); it != mSessionUclamp.end();) {
            if (it->second.expiry <= now) {
                it = mSessionUclamp.erase(it);
            } else {
                consider(it->second.expiry);
                ++it;
            }
        }

        applyPolicyLocked();

        if (hasExpiry) {
            mCv.wait_until(lock, nextWake);
        } else {
            mCv.wait(lock);
        }
    }
}

void Power::applyPolicyLocked() {
    const auto now = std::chrono::steady_clock::now();
    const bool displayImminent = (mDisplayImminentExpiry > now);
    const bool interactActive = (mInteractionExpiry > now) || displayImminent;
    const bool launchActive = mLaunch && (mLaunchExpiry > now);
    const bool extraBoostActive = (mAudioCameraExpiry > now);

    int32_t sessionMaxUclamp = 0;
    for (const auto& [id, vote] : mSessionUclamp) {
        (void)id;
        if (vote.expiry > now) {
            sessionMaxUclamp = std::max(sessionMaxUclamp, vote.uclamp);
        }
    }

    int p0Min = kLittleMinIdle;
    int p0Max = kLittleMaxDefault;
    int p4Min = kBigMinIdle;
    int p4Max = kBigMaxDefault;
    int uclampMin = 0;
    int latSens = 0;
    int waltBoost = 0;
    int64_t gpuMin = kGpuMinIdle;
    int64_t ddrMin = kDdrMinIdle;

    if (!mInteractive) {
        p0Max = kLittleMaxLowPower;
        p4Max = kBigMaxSustained;
    } else if (mLowPower) {
        p0Max = kLittleMaxLowPower;
        p4Max = kBigMaxLowPower;
    } else if (mSustained) {
        p4Max = kBigMaxSustained;
    }

    if (mFixedPerf) {
        p0Min = std::max(p0Min, kLittleMinFixed);
        p4Min = std::max(p4Min, kBigMinFixed);
        gpuMin = std::max(gpuMin, kGpuMinRender);
        ddrMin = std::max(ddrMin, kDdrMinRender);
        uclampMin = std::max(uclampMin, 50);
        waltBoost = 1;
    } else if (launchActive && !mLowPower) {
        p0Min = std::max(p0Min, kLittleMinLaunch);
        p4Min = std::max(p4Min, kBigMinLaunch);
        gpuMin = std::max(gpuMin, kGpuMinLaunch);
        ddrMin = std::max(ddrMin, kDdrMinLaunch);
        uclampMin = std::max(uclampMin, 60);
        waltBoost = 1;
    } else if ((mExpensiveRendering || mGame) && !mLowPower) {
        p0Min = std::max(p0Min, kLittleMinRender);
        p4Min = std::max(p4Min, kBigMinRender);
        gpuMin = std::max(gpuMin, kGpuMinRender);
        ddrMin = std::max(ddrMin, kDdrMinRender);
        uclampMin = std::max(uclampMin, 40);
        waltBoost = 1;
    } else if ((interactActive || extraBoostActive) && mInteractive && !mLowPower) {
        p0Min = std::max(p0Min, kLittleMinInteract);
        p4Min = std::max(p4Min, kBigMinInteract);
        gpuMin = std::max(gpuMin, kGpuMinInteract);
        ddrMin = std::max(ddrMin, kDdrMinInteract);
        uclampMin = std::max(uclampMin, 30);
        latSens = 1;
        if (displayImminent || sessionMaxUclamp >= 30) {
            waltBoost = 1;
        }
    }

    if (mFixedPerf || launchActive || mExpensiveRendering || mGame) {
        latSens = 1;
    }

    if (mInteractive && !mLowPower && sessionMaxUclamp > 0) {
        uclampMin = std::max(uclampMin, sessionMaxUclamp);
        latSens = 1;
        if (sessionMaxUclamp >= 35) {
            p0Min = std::max(p0Min, kLittleMinInteract);
            p4Min = std::max(p4Min, kBigMinInteract);
            gpuMin = std::max(gpuMin, kGpuMinInteract);
            ddrMin = std::max(ddrMin, kDdrMinInteract);
            waltBoost = 1;
        }
    }

    p0Min = std::min(p0Min, p0Max);
    p4Min = std::min(p4Min, p4Max);

    const bool isIdle = !mFixedPerf && !launchActive && !mExpensiveRendering && !mGame &&
                        !interactActive && !extraBoostActive && (sessionMaxUclamp == 0);
    const bool forceIdleSync = isIdle && !mLast.idleSynced;

    if (mLast.policy0Max != p0Max) {
        if (writeNode(kPolicy0MaxPath, std::to_string(p0Max))) mLast.policy0Max = p0Max;
    }
    if (forceIdleSync || mLast.policy0Min != p0Min) {
        if (writeNode(kPolicy0MinPath, std::to_string(p0Min))) mLast.policy0Min = p0Min;
    }
    if (mLast.policy4Max != p4Max) {
        if (writeNode(kPolicy4MaxPath, std::to_string(p4Max))) mLast.policy4Max = p4Max;
    }
    if (forceIdleSync || mLast.policy4Min != p4Min) {
        if (writeNode(kPolicy4MinPath, std::to_string(p4Min))) mLast.policy4Min = p4Min;
    }
    if (forceIdleSync || mLast.uclampMin != uclampMin) {
        if (writeNode(kUclampMinPath, std::to_string(uclampMin))) mLast.uclampMin = uclampMin;
    }
    mLast.idleSynced = isIdle;
    if (mLast.latencySensitive != latSens) {
        if (writeNode(kLatencySensPath, std::to_string(latSens))) mLast.latencySensitive = latSens;
    }
    if (mLast.waltBoost != waltBoost) {
        if (writeNode(kWaltBoostPath, std::to_string(waltBoost))) mLast.waltBoost = waltBoost;
    }
    if (mLast.gpuMin != gpuMin) {
        if (writeNode(kGpuMinFreqPath, std::to_string(gpuMin))) mLast.gpuMin = gpuMin;
    }
    if (mLast.ddrMin != ddrMin) {
        if (writeNode(kDdrBwmonMinPath, std::to_string(ddrMin))) mLast.ddrMin = ddrMin;
    }
}

ScopedAStatus Power::setMode(Mode type, bool enabled) {
    std::lock_guard<std::mutex> lock(mLock);
    switch (type) {
        case Mode::LOW_POWER:
            mLowPower = enabled;
            break;
        case Mode::SUSTAINED_PERFORMANCE:
            mSustained = enabled;
            break;
        case Mode::FIXED_PERFORMANCE:
            mFixedPerf = enabled;
            break;
        case Mode::LAUNCH:
            mLaunch = enabled;
            mLaunchExpiry = enabled ? (std::chrono::steady_clock::now() +
                                       std::chrono::milliseconds(kLaunchWatchdogMs))
                                    : std::chrono::steady_clock::time_point{};
            break;
        case Mode::EXPENSIVE_RENDERING:
            mExpensiveRendering = enabled;
            break;
        case Mode::INTERACTIVE:
            mInteractive = enabled;
            if (!enabled) {
                mInteractionExpiry = std::chrono::steady_clock::time_point{};
                mDisplayImminentExpiry = std::chrono::steady_clock::time_point{};
            }
            break;
        case Mode::DISPLAY_INACTIVE:
            mInteractive = !enabled;
            break;
        case Mode::GAME:
            mGame = enabled;
            break;
        case Mode::CAMERA_STREAMING_LOW:
        case Mode::CAMERA_STREAMING_MID:
        case Mode::CAMERA_STREAMING_HIGH:
        case Mode::AUDIO_STREAMING_LOW_LATENCY:
            if (enabled) {
                mAudioCameraExpiry = std::chrono::steady_clock::now() +
                                     std::chrono::milliseconds(1000);
            }
            break;
        default:
            break;
    }
    applyPolicyLocked();
    mCv.notify_all();
    return ScopedAStatus::ok();
}

ScopedAStatus Power::isModeSupported(Mode type, bool* _aidl_return) {
    switch (type) {
        case Mode::LOW_POWER:
        case Mode::SUSTAINED_PERFORMANCE:
        case Mode::FIXED_PERFORMANCE:
        case Mode::LAUNCH:
        case Mode::EXPENSIVE_RENDERING:
        case Mode::INTERACTIVE:
        case Mode::DISPLAY_INACTIVE:
        case Mode::AUDIO_STREAMING_LOW_LATENCY:
        case Mode::CAMERA_STREAMING_LOW:
        case Mode::CAMERA_STREAMING_MID:
        case Mode::CAMERA_STREAMING_HIGH:
        case Mode::GAME:
            *_aidl_return = true;
            break;
        default:
            *_aidl_return = false;
            break;
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Power::setBoost(Boost type, int32_t durationMs) {
    std::lock_guard<std::mutex> lock(mLock);
    const auto now = std::chrono::steady_clock::now();
    int effectiveMs = (durationMs > 0) ? std::min(durationMs, kMaxBoostMs) : kDefaultInteractionMs;
    const bool cancel = (durationMs < 0);

    switch (type) {
        case Boost::INTERACTION:
            mInteractionExpiry = cancel ? std::chrono::steady_clock::time_point{}
                                        : std::max(mInteractionExpiry,
                                                   now + std::chrono::milliseconds(effectiveMs));
            break;
        case Boost::DISPLAY_UPDATE_IMMINENT:
            mDisplayImminentExpiry =
                    cancel ? std::chrono::steady_clock::time_point{}
                           : std::max(mDisplayImminentExpiry,
                                      now + std::chrono::milliseconds(
                                                    durationMs > 0 ? std::clamp(durationMs, 100, 200)
                                                                   : 120));
            break;
        case Boost::AUDIO_LAUNCH:
        case Boost::CAMERA_LAUNCH:
        case Boost::CAMERA_SHOT:
            mAudioCameraExpiry = cancel ? std::chrono::steady_clock::time_point{}
                                        : std::max(mAudioCameraExpiry,
                                                   now + std::chrono::milliseconds(effectiveMs));
            break;
        default:
            break;
    }
    applyPolicyLocked();
    mCv.notify_all();
    return ScopedAStatus::ok();
}

ScopedAStatus Power::isBoostSupported(Boost type, bool* _aidl_return) {
    switch (type) {
        case Boost::INTERACTION:
        case Boost::DISPLAY_UPDATE_IMMINENT:
        case Boost::AUDIO_LAUNCH:
        case Boost::CAMERA_LAUNCH:
        case Boost::CAMERA_SHOT:
            *_aidl_return = true;
            break;
        default:
            *_aidl_return = false;
            break;
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Power::createHintSession(int32_t tgid, int32_t uid,
                                       const std::vector<int32_t>& threadIds,
                                       int64_t durationNanos,
                                       std::shared_ptr<IPowerHintSession>* _aidl_return) {
    if (threadIds.empty() || durationNanos <= 0) {
        *_aidl_return = nullptr;
        return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    uint64_t id = 0;
    {
        std::lock_guard<std::mutex> lock(mLock);
        id = mNextSessionId++;
    }
    auto session = ndk::SharedRefBase::make<PowerHintSession>(
            this, id, tgid, uid, threadIds, durationNanos);
    *_aidl_return = session;
    return ScopedAStatus::ok();
}

ScopedAStatus Power::createHintSessionWithConfig(
        int32_t tgid, int32_t uid, const std::vector<int32_t>& threadIds, int64_t durationNanos,
        SessionTag, SessionConfig* config, std::shared_ptr<IPowerHintSession>* _aidl_return) {
    auto status = createHintSession(tgid, uid, threadIds, durationNanos, _aidl_return);
    if (status.isOk() && *_aidl_return && config) {
        static_cast<PowerHintSession*>(_aidl_return->get())->getSessionConfig(config);
    }
    return status;
}

ScopedAStatus Power::getHintSessionPreferredRate(int64_t* outNanoseconds) {
    *outNanoseconds = 4000000;
    return ScopedAStatus::ok();
}

ScopedAStatus Power::getSessionChannel(int32_t, int32_t, ChannelConfig*) {
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Power::closeSessionChannel(int32_t, int32_t) {
    return ScopedAStatus::ok();
}

ScopedAStatus Power::getSupportInfo(SupportInfo* _aidl_return) {
    SupportInfo info{};
    info.usesSessions = true;
    info.modes = (1LL << static_cast<int>(Mode::LOW_POWER)) |
                 (1LL << static_cast<int>(Mode::SUSTAINED_PERFORMANCE)) |
                 (1LL << static_cast<int>(Mode::FIXED_PERFORMANCE)) |
                 (1LL << static_cast<int>(Mode::LAUNCH)) |
                 (1LL << static_cast<int>(Mode::EXPENSIVE_RENDERING)) |
                 (1LL << static_cast<int>(Mode::INTERACTIVE)) |
                 (1LL << static_cast<int>(Mode::DISPLAY_INACTIVE)) |
                 (1LL << static_cast<int>(Mode::AUDIO_STREAMING_LOW_LATENCY)) |
                 (1LL << static_cast<int>(Mode::CAMERA_STREAMING_LOW)) |
                 (1LL << static_cast<int>(Mode::CAMERA_STREAMING_MID)) |
                 (1LL << static_cast<int>(Mode::CAMERA_STREAMING_HIGH)) |
                 (1LL << static_cast<int>(Mode::GAME));
    info.boosts = (1LL << static_cast<int>(Boost::INTERACTION)) |
                  (1LL << static_cast<int>(Boost::DISPLAY_UPDATE_IMMINENT)) |
                  (1LL << static_cast<int>(Boost::AUDIO_LAUNCH)) |
                  (1LL << static_cast<int>(Boost::CAMERA_LAUNCH)) |
                  (1LL << static_cast<int>(Boost::CAMERA_SHOT));
    info.sessionHints = (1LL << static_cast<int>(SessionHint::CPU_LOAD_UP)) |
                        (1LL << static_cast<int>(SessionHint::CPU_LOAD_DOWN)) |
                        (1LL << static_cast<int>(SessionHint::CPU_LOAD_RESET)) |
                        (1LL << static_cast<int>(SessionHint::CPU_LOAD_RESUME)) |
                        (1LL << static_cast<int>(SessionHint::CPU_LOAD_SPIKE)) |
                        (1LL << static_cast<int>(SessionHint::GPU_LOAD_UP)) |
                        (1LL << static_cast<int>(SessionHint::GPU_LOAD_DOWN)) |
                        (1LL << static_cast<int>(SessionHint::GPU_LOAD_RESET)) |
                        (1LL << static_cast<int>(SessionHint::GPU_LOAD_SPIKE));
    info.sessionModes = (1LL << static_cast<int>(SessionMode::POWER_EFFICIENCY)) |
                        (1LL << static_cast<int>(SessionMode::GRAPHICS_PIPELINE));
    info.sessionTags = 0;
    info.compositionData = {.isSupported = false,
                            .disableGpuFences = false,
                            .maxBatchSize = 1,
                            .alwaysBatch = false};
    info.headroom = {.isCpuSupported = false,
                     .isGpuSupported = false,
                     .cpuMinIntervalMillis = 0,
                     .gpuMinIntervalMillis = 0};
    *_aidl_return = info;
    return ScopedAStatus::ok();
}

ScopedAStatus Power::getCpuHeadroom(const CpuHeadroomParams&, CpuHeadroomResult*) {
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Power::getGpuHeadroom(const GpuHeadroomParams&, GpuHeadroomResult*) {
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Power::sendCompositionData(const std::vector<CompositionData>&) {
    return ScopedAStatus::ok();
}

ScopedAStatus Power::sendCompositionUpdate(const CompositionUpdate&) {
    return ScopedAStatus::ok();
}

ScopedAStatus Power::setNodeCeiling(const std::string&, int64_t, int64_t) {
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Power::clearNodeCeiling(const std::string&) {
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

void Power::notifyRenderFrame(bool spike) {
    std::lock_guard<std::mutex> lock(mLock);
    const auto now = std::chrono::steady_clock::now();
    mDisplayImminentExpiry = std::max(
            mDisplayImminentExpiry, now + std::chrono::milliseconds(spike ? 250 : 120));
    applyPolicyLocked();
    mCv.notify_all();
}

void Power::updateSessionVote(uint64_t sessionId, int32_t uclampMin) {
    std::lock_guard<std::mutex> lock(mLock);
    if (uclampMin <= 0) {
        mSessionUclamp.erase(sessionId);
    } else {
        mSessionUclamp[sessionId] = {
                uclampMin,
                std::chrono::steady_clock::now() + std::chrono::milliseconds(kSessionVoteTtlMs)};
    }
    applyPolicyLocked();
    mCv.notify_all();
}

void Power::removeSession(uint64_t sessionId) {
    std::lock_guard<std::mutex> lock(mLock);
    mSessionUclamp.erase(sessionId);
    applyPolicyLocked();
}

}  // namespace aidl::android::hardware::power::impl::tapas
