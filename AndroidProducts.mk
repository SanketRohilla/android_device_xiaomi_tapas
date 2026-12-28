#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

PRODUCT_MAKEFILES := \
    $(LOCAL_DIR)/custom_tapas.mk \
    $(LOCAL_DIR)/lineage_tapas.mk

COMMON_LUNCH_CHOICES := \
    custom_tapas-cp4a-userdebug \
    lineage_tapas-cp4a-userdebug
