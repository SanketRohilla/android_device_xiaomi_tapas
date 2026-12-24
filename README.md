# Device configuration for Xiaomi Redmi Note 12 4G (`tapas` / `topaz`)

Device tree for LineageOS 24.0 (Android 17) on the Xiaomi Redmi Note 12 4G (`tapas`, and `topaz` for NFC variants).

## Specs

- **SoC:** Qualcomm Snapdragon 685 (`SM6225`)
- **RAM / Storage:** 4/6/8 GB LPDDR4X, 64/128/256 GB UFS 2.2
- **Display:** 6.67" 1080x2400 AMOLED, 120Hz
- **Battery:** 5000 mAh
- **Kernel:** Linux 7.3 (`cronoxremix-7.3.11`)

## Setup & Build

Add [`local_manifests/tapas.xml`](local_manifests/tapas.xml) to `.repo/local_manifests/` before running `repo sync`:

```bash
source build/envsetup.sh
breakfast tapas
m bacon
```

You can also use [`scripts/build_lineage24.sh`](scripts/build_lineage24.sh) (`--sync-only`, `--validate-only`, or `--full`).

To port to another ROM, duplicate [`lineage_tapas.mk`](lineage_tapas.mk), update `AndroidProducts.mk`, and swap out the Lineage makefile/packages there (`device.mk` and `BoardConfig.mk` are kept generic).
