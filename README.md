# android_device_xiaomi_tapas

Clean-room, open-source Android 17 (`lineage-24.0` / multi-ROM portable) device tree for **Xiaomi Redmi Note 12 4G** (`tapas` / NFC `topaz`).

## Hardware Summary

| Component | Details |
|---|---|
| SoC | Qualcomm Snapdragon 685 (`SM6225` / `bengal`) |
| Codename / Assert | `tapas` (non-NFC), `topaz` (ST21NFC), SKU `m7g`/`m7in`/`m7l`/`m7n`/`um7in` |
| Kernel | `Linux 7.3.11-cronoxremix-v1.0` (`SanketRohilla/android_kernel_xiaomi_sm6225_7.3`, `cronoxremix-7.3.11`) |
| Kernel Prebuilt Staging | `device/xiaomi/tapas-kernel` (`Image`, `dtb.img`, `dtbo.img`, Stage-1 & Stage-2 `.ko`s; `noksu` / `bakasu` / `ksunext` variants supported via `sync-from-ci.sh`) |
| Display | 6.67" AMOLED 1080x2400 @ 120Hz (`mi_disp_k73`, `/sys/class/mi_display/disp-DSI-0/disp_param`) |
| Touch | Goodix GT9896 / FocalTech FT3519T (`xiaomi_touch`, `/dev/xiaomi-touch`) |
| Vibrator | Fixed-voltage GPIO ERM (`leds-qpnp-vibrator-ldo-tz.ko`, open-source `android.hardware.vibrator-service.tapas` AIDL V2) |
| Fingerprint | Goodix / FPC side-mounted (`/dev/goodix_fp`, `/dev/fpc1020`) |
| NFC (`topaz` only) | STMicroelectronics ST21NFC (`/dev/st21nfc`, `ro.boot.hwname=topaz`) |
| Partition Layout | Dynamic Partitions + Virtual A/B (`init_boot` + `vendor_boot` Boot Header v4, EROFS + F2FS) |
| Shipping / Vendor Level | API 33 (`OS2.0.210.0.VMTMIXM` stock firmware base) |

## Repository Setup (`lineage-24.0`)

Copy [`local_manifests/tapas.xml`](local_manifests/tapas.xml) into `.repo/local_manifests/tapas.xml` inside your Android 17 source tree before `repo sync`:

- `device/xiaomi/tapas` (`lineage-24.0`)
- `device/xiaomi/tapas-kernel` (`lineage-24.0`)
- `vendor/xiaomi/tapas` (`lineage-24.0`)
- `kernel/xiaomi/sm6225` (`cronoxremix-7.3.11`)
- `hardware/xiaomi` (`lineage-24.0`)
- `hardware/lineage/compat` (`lineage-24.0`)

### Building

```bash
source build/envsetup.sh
breakfast tapas
m bacon
```

To switch kernel root/SU variant in `device/xiaomi/tapas-kernel`, run `sync-from-ci.sh <path-to-ci-variant-out>` (`noksu`, `bakasu`, or `ksunext`).

## Multi-ROM Porting

`BoardConfig.mk` and `device.mk` contain no Lineage-specific build hooks or resource overlays:

1. Clone [`lineage_tapas.mk`](lineage_tapas.mk) as `<rom>_tapas.mk`.
2. Update `AndroidProducts.mk` and replace `vendor/lineage/config/common_full_phone.mk` with your ROM's common phone makefile and `PRODUCT_NAME := <rom>_tapas`.
3. Keep `PRODUCT_PACKAGES` compat shims (`libcrypto-v33`, `libssl-v33`, `libstagefright_foundation-v33`, `libtinyxml2-v34`) and `XiaomiParts` (`system_ext_specific`, `SettingsLibDefaults` only — no ROM-specific SDK dependencies).
