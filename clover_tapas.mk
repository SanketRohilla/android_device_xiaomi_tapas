#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Inherit from tapas device
TARGET_USES_MIUI_CAMERA ?= $(if $(wildcard device/xiaomi/tapas-miuicamera/device.mk),true,false)

$(call inherit-product, device/xiaomi/tapas/device.mk)

# Inherit some common Lineage stuff.
$(call inherit-product-if-exists, vendor/clover/config/common_full_phone.mk)

# LineageSDK & Health removed for Clover

PRODUCT_NAME := clover_tapas
CLOVER_MAINTAINER := SanketRohilla-TeamRemixReborn
WITH_GMS := true
PRODUCT_DEVICE := tapas
PRODUCT_MANUFACTURER := Xiaomi
PRODUCT_BRAND := Redmi
PRODUCT_MODEL := Redmi Note 12

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

PRODUCT_BUILD_PROP_OVERRIDES += \
    BuildDesc="tapas_global-user 15 AQ3A.240829.003 OS2.0.210.0.VMTMIXM release-keys" \
    BuildFingerprint=Redmi/tapas_global/tapas:15/AQ3A.240829.003/OS2.0.210.0.VMTMIXM:user/release-keys

-include vendor/clover-priv/keys/keys.mk
