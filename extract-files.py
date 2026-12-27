#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.fixups_blob import (
    blob_fixup,
    blob_fixups_user_type,
)
from extract_utils.fixups_lib import (
    lib_fixups,
    lib_fixups_user_type,
)
from extract_utils.main import (
    ExtractUtils,
    ExtractUtilsModule,
)

namespace_imports = [
    'device/xiaomi/tapas',
    'hardware/xiaomi',
    'vendor/qcom/opensource/commonsys/display',
    'vendor/qcom/opensource/commonsys-intf/display',
    'vendor/qcom/opensource/dataservices',
    'vendor/qcom/opensource/display',
]


def lib_fixup_keep(lib: str, partition: str, *args, **kwargs):
    return lib


lib_fixups: lib_fixups_user_type = {
    **lib_fixups,
    (
        'libprotobuf-cpp-lite-3.9.1',
        'libprotobuf-cpp-full-3.9.1',
    ): lib_fixup_keep,
    'libmisight_shim': lib_fixup_keep,
}

blob_fixups: blob_fixups_user_type = {
    (
        'vendor/lib/hw/audio.primary.bengal.so',
        'vendor/lib64/hw/audio.primary.bengal.so',
    ): blob_fixup()
        .replace_needed('libmisight.so', 'libmisight_shim.so'),
    (
        'vendor/bin/hw/android.hardware.security.keymint-service-qti',
        'vendor/lib64/libqtikeymint.so',
    ): blob_fixup()
        .replace_needed('libcrypto.so', 'libcrypto-v33.so')
        .add_needed('android.hardware.security.rkp-V3-ndk.so'),
    (
        'vendor/bin/qms',
        'vendor/bin/xtwifi-client',
        'vendor/lib/libkeymasterdeviceutils.so',
        'vendor/lib/libkeymasterutils.so',
        'vendor/lib/liblbs_core.so',
        'vendor/lib/libqtikeymaster4.so',
        'vendor/lib/libwifi-hal-qcom.so',
        'vendor/lib64/libkeymasterdeviceutils.so',
        'vendor/lib64/libkeymasterutils.so',
        'vendor/lib64/liblbs_core.so',
        'vendor/lib64/libqcc_sdk.so',
        'vendor/lib64/libqtikeymaster4.so',
        'vendor/lib64/libwifi-hal-qcom.so',
        'vendor/lib64/libwifi-hal.so',
        'vendor/lib64/libwvaidl.so',
    ): blob_fixup()
        .replace_needed('libcrypto.so', 'libcrypto-v33.so'),
    (
        'vendor/bin/edgnss-daemon',
        'vendor/lib/libloc_base_util.so',
        'vendor/lib64/libloc_base_util.so',
    ): blob_fixup()
        .replace_needed('libssl.so', 'libssl-v33.so'),
    (
        'vendor/bin/mi_thermald',
        'vendor/bin/shsusrd',
        'vendor/bin/xtra-daemon',
        'vendor/lib/lib-imsdpl.so',
        'vendor/lib/libpal_net_if.so',
        'vendor/lib64/lib-imsdpl.so',
        'vendor/lib64/libpal_net_if.so',
    ): blob_fixup()
        .replace_needed('libcrypto.so', 'libcrypto-v33.so')
        .replace_needed('libssl.so', 'libssl-v33.so'),
    (
        'vendor/lib/hw/displayfeature.default.so',
        'vendor/lib/libcodec2_vndk.so',
        'vendor/lib64/hw/displayfeature.default.so',
        'vendor/lib64/libcodec2_vndk.so',
        'vendor/lib64/soundfx/libmisoundfx.so',
    ): blob_fixup()
        .replace_needed('libstagefright_foundation.so', 'libstagefright_foundation-v33.so'),
    (
        'vendor/lib/android.hardware.camera.provider@2.4-external.so',
        'vendor/lib/camera.device@3.4-external-impl.so',
        'vendor/lib/camera.device@3.5-external-impl.so',
        'vendor/lib/camera.device@3.6-external-impl.so',
        'vendor/lib/hw/android.hardware.camera.provider@2.4-impl.so',
        'vendor/lib/libeffectsconfig.so',
        'vendor/lib64/android.hardware.camera.provider@2.4-external.so',
        'vendor/lib64/camera.device@3.4-external-impl.so',
        'vendor/lib64/camera.device@3.5-external-impl.so',
        'vendor/lib64/camera.device@3.6-external-impl.so',
        'vendor/lib64/hw/android.hardware.camera.provider@2.4-impl.so',
        'vendor/lib64/libdpps.so',
        'vendor/lib64/libeffectsconfig.so',
    ): blob_fixup()
        .replace_needed('libtinyxml2.so', 'libtinyxml2-v34.so'),
    (
        'vendor/lib/camera/components/com.qti.node.dewarp.so',
        'vendor/lib/camera/components/com.vidhance.node.processing.so',
        'vendor/lib64/camera/components/com.qti.node.dewarp.so',
        'vendor/lib64/camera/components/com.vidhance.node.processing.so',
    ): blob_fixup()
        .replace_needed('libui.so', 'libui-v34.so'),
    (
        'vendor/etc/libnfc-hal-st.conf',
        'vendor/etc/libnfc-nci.conf',
    ): blob_fixup()
        .regex_replace('/data/nfc', '/data/vendor/nfc'),
    'vendor/etc/init/android.hardware.gnss-aidl-service-qti.rc': blob_fixup()
        .regex_replace(' vendor_ssgtzd', ''),
    (
        'vendor/etc/seccomp_policy/c2audio.vendor.ext-arm.policy',
        'vendor/etc/seccomp_policy/c2audio.vendor.ext-arm64.policy',
    ): blob_fixup()
        .add_line_if_missing('setsockopt: 1'),
    (
        'vendor/lib/libqcrilNr.so',
        'vendor/lib/libril-db.so',
        'vendor/lib64/libqcrilNr.so',
        'vendor/lib64/libril-db.so',
    ): blob_fixup()
        .binary_regex_replace(rb'persist\.vendor\.radio\.poweron_opt', rb'persist.vendor.radio.poweron_ign'),
    'vendor/etc/qcril_database/upgrade/config/6.0_config.sql': blob_fixup()
        .regex_replace('persist.vendor.radio.poweron_opt', 'persist.vendor.radio.poweron_ign'),
}  # fmt: skip

module = ExtractUtilsModule(
    'tapas',
    'xiaomi',
    blob_fixups=blob_fixups,
    lib_fixups=lib_fixups,
    namespace_imports=namespace_imports,
)

if __name__ == '__main__':
    utils = ExtractUtils.device(module)
    utils.run()
