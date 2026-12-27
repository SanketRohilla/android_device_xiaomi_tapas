/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/light/BnLights.h>

#include <cstdint>
#include <mutex>
#include <vector>

namespace aidl::android::hardware::light {

class Lights : public BnLights {
  public:
    Lights();

    ndk::ScopedAStatus setLightState(int32_t id, const HwLightState& state) override;
    ndk::ScopedAStatus getLights(std::vector<HwLight>* _aidl_return) override;
    ndk::ScopedAStatus setLightEffects(const std::vector<HwLightEffect>& effects) override;

  private:
    uint32_t scaleBrightness(uint32_t argb) const;

    std::mutex mLock;
    uint32_t mMaxBrightness;
    std::vector<HwLight> mLights;
};

}  // namespace aidl::android::hardware::light
