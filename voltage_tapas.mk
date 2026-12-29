#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

TARGET_USES_MIUI_CAMERA ?= $(if $(wildcard device/xiaomi/tapas-miuicamera/device.mk),true,false)
VOLTAGE_MAINTAINER := SanketRohilla-TeamRemixReborn

$(call inherit-product, device/xiaomi/tapas/device.mk)

$(call inherit-product-if-exists, vendor/voltage/config/common_full_phone.mk)

# VoltageOS puts pm.dexopt.* into PRODUCT_VENDOR_PROPERTIES (/vendor/build.prop),
# which Android 17 vendor_init cannot set (future_pm_prop denial -> InitFatalReboot).
PRODUCT_PRODUCT_PROPERTIES += $(filter pm.dexopt.%,$(PRODUCT_VENDOR_PROPERTIES))
PRODUCT_VENDOR_PROPERTIES := $(filter-out pm.dexopt.%,$(PRODUCT_VENDOR_PROPERTIES))

PRODUCT_NAME := voltage_tapas
PRODUCT_DEVICE := tapas
PRODUCT_MANUFACTURER := Xiaomi
PRODUCT_BRAND := Redmi
PRODUCT_MODEL := Redmi Note 12

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

PRODUCT_BUILD_PROP_OVERRIDES += \
    BuildDesc="tapas_global-user 15 AQ3A.240829.003 OS2.0.210.0.VMTMIXM release-keys" \
    BuildFingerprint=Redmi/tapas_global/tapas:15/AQ3A.240829.003/OS2.0.210.0.VMTMIXM:user/release-keys
