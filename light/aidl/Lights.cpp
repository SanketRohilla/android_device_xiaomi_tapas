/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.light-service.tapas"

#include "Lights.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

#include <algorithm>
#include <string>

namespace aidl::android::hardware::light {

namespace {

constexpr const char* kBrightnessPath = "/sys/class/backlight/panel0-backlight/brightness";
constexpr const char* kMaxBrightnessPath = "/sys/class/backlight/panel0-backlight/max_brightness";
constexpr uint32_t kDefaultMaxBrightness = 2047;
constexpr uint32_t kMinVisibleBacklight = 32;
constexpr int32_t kBacklightId = 0;

}  // namespace

Lights::Lights() : mMaxBrightness(kDefaultMaxBrightness) {
    std::string content;
    if (::android::base::ReadFileToString(kMaxBrightnessPath, &content)) {
        uint32_t parsed = 0;
        if (::android::base::ParseUint(::android::base::Trim(content), &parsed) && parsed > 0) {
            mMaxBrightness = parsed;
        }
    }

    mLights.push_back(HwLight{
            .id = kBacklightId,
            .ordinal = 0,
            .type = LightType::BACKLIGHT,
            .minUpdatePeriodMillis = 0,
    });
}

uint32_t Lights::scaleBrightness(uint32_t argb) const {
    const uint32_t r = (argb >> 16) & 0xFF;
    const uint32_t g = (argb >> 8) & 0xFF;
    const uint32_t b = argb & 0xFF;
    const uint32_t luma = (77 * r + 150 * g + 29 * b) >> 8;
    if (luma == 0) {
        return 0;
    }
    const uint32_t floorLevel = std::min(kMinVisibleBacklight, mMaxBrightness);
    const uint32_t span = mMaxBrightness - floorLevel;
    return floorLevel + ((luma - 1) * span) / 254;
}

ndk::ScopedAStatus Lights::setLightState(int32_t id, const HwLightState& state) {
    if (id != kBacklightId) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    std::lock_guard<std::mutex> lock(mLock);
    const uint32_t level = scaleBrightness(static_cast<uint32_t>(state.color));
    if (!::android::base::WriteStringToFile(std::to_string(level), kBrightnessPath)) {
        PLOG(ERROR) << "Failed writing brightness " << level << " to " << kBrightnessPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Lights::getLights(std::vector<HwLight>* _aidl_return) {
    *_aidl_return = mLights;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Lights::setLightEffects(const std::vector<HwLightEffect>&) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

}  // namespace aidl::android::hardware::light
