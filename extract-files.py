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
        'vendor/lib64/libqtikeymint.so',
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
        'vendor/lib64/libeffectsconfig.so',
    ): blob_fixup()
        .replace_needed('libtinyxml2.so', 'libtinyxml2-v34.so'),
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
