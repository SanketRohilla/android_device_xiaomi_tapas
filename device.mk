#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

# Dynamic Partitions & Virtual A/B
PRODUCT_USE_DYNAMIC_PARTITIONS := true
PRODUCT_BUILD_VENDOR_DLKM_IMAGE := true
PRODUCT_SHIPPING_API_LEVEL := 33
PRODUCT_OTA_ENFORCE_VINTF_KERNEL_REQUIREMENTS := false

$(call inherit-product, $(SRC_TARGET_DIR)/product/virtual_ab_ota/launch_with_vendor_ramdisk.mk)

AB_OTA_POSTINSTALL_CONFIG += \
    RUN_POSTINSTALL_system=true \
    POSTINSTALL_PATH_system=system/bin/otapreopt_script \
    FILESYSTEM_TYPE_system=erofs \
    POSTINSTALL_OPTIONAL_system=true \
    RUN_POSTINSTALL_vendor=true \
    POSTINSTALL_PATH_vendor=bin/checkpoint_gc \
    FILESYSTEM_TYPE_vendor=erofs \
    POSTINSTALL_OPTIONAL_vendor=true

AB_OTA_PARTITIONS += \
    boot \
    dtbo \
    init_boot \
    odm \
    product \
    system \
    system_ext \
    vbmeta \
    vbmeta_system \
    vendor \
    vendor_boot \
    vendor_dlkm

PRODUCT_PACKAGES += \
    checkpoint_gc \
    otapreopt_script \
    update_engine \
    update_engine_sideload \
    update_verifier \
    fastbootd

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH)

# Open-Source AIDL HALs
PRODUCT_PACKAGES += \
    android.hardware.boot-service.qti \
    android.hardware.boot-service.qti.recovery \
    android.hardware.bluetooth.audio-impl \
    android.hardware.health-service.qti \
    android.hardware.health-service.qti_recovery \
    android.hardware.ir-service.example \
    android.hardware.lights-service.qti \
    android.hardware.memtrack-service.qti \
    android.hardware.power-service.qti \
    android.hardware.usb-service.qti \
    android.hardware.usb.gadget-service.qti \
    android.hardware.vibrator-service.qti \
    android.hardware.wifi-service

# Fstab
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/fstab.default:$(TARGET_COPY_OUT_VENDOR)/etc/fstab.default \
    $(LOCAL_PATH)/configs/fstab.default:$(TARGET_COPY_OUT_VENDOR_RAMDISK)/first_stage_ramdisk/fstab.default

# Init
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/init/init.tapas.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.tapas.rc

# NFC SKU Permissions (topaz / m7n)
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n/android.hardware.nfc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n/android.hardware.nfc.hce.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n/android.hardware.nfc.hcef.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n/android.hardware.nfc.uicc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n/android.hardware.se.omapi.uicc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n_ss/android.hardware.nfc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n_ss/android.hardware.nfc.hce.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n_ss/android.hardware.nfc.hcef.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n_ss/android.hardware.nfc.uicc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_m7n_ss/android.hardware.se.omapi.uicc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_um7n/android.hardware.nfc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_um7n/android.hardware.nfc.hce.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_um7n/android.hardware.nfc.hcef.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.nfc.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_um7n/android.hardware.nfc.uicc.xml \
    $(LOCAL_PATH)/configs/permissions/nfc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_um7n/android.hardware.se.omapi.uicc.xml

# Standalone RRO Overlays
PRODUCT_PACKAGES += \
    TapasFrameworksOverlay \
    TapasSystemUIOverlay \
    TapasSettingsOverlay \
    TapasWifiOverlay

# XiaomiParts (Phase 3)
# PRODUCT_PACKAGES += XiaomiParts

# Proprietary Vendor Tree
$(call inherit-product-if-exists, vendor/xiaomi/tapas/tapas-vendor.mk)
