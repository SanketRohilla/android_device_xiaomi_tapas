#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

TARGET_USES_MIUI_CAMERA := true
WITH_GMS := true
AXION_MAINTAINER := SanketRohilla-TeamRemixReborn
AXION_PROCESSOR := Snapdragon_685
AXION_CAMERA_REAR_INFO := 50MP+8MP+2MP
AXION_CAMERA_FRONT_INFO := 13MP

$(call inherit-product, device/xiaomi/tapas/device.mk)

$(call inherit-product-if-exists, vendor/lineage/config/common_full_phone.mk)

PRODUCT_PACKAGES += \
    TapasLineageSDKOverlay \
    vendor.lineage.health-service.default

$(call soong_config_set,lineage_health,charging_control_charging_path,/sys/class/qcom-battery/input_suspend)
$(call soong_config_set,lineage_health,charging_control_charging_enabled,0)
$(call soong_config_set,lineage_health,charging_control_charging_disabled,1)

PRODUCT_NAME := lineage_tapas
PRODUCT_DEVICE := tapas
PRODUCT_MANUFACTURER := Xiaomi
PRODUCT_BRAND := Redmi
PRODUCT_MODEL := Redmi Note 12

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

PRODUCT_BUILD_PROP_OVERRIDES += \
    BuildDesc="tapas_global-user 15 AQ3A.240829.003 OS2.0.210.0.VMTMIXM release-keys" \
    BuildFingerprint=Redmi/tapas_global/tapas:15/AQ3A.240829.003/OS2.0.210.0.VMTMIXM:user/release-keys
