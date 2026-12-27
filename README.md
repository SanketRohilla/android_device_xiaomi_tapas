# Device configuration for Xiaomi Redmi Note 12 4G (`tapas` / `topaz`)

Device tree for LineageOS 24.0 and custom Android 17 ROMs on the Xiaomi Redmi Note 12 4G (`tapas`, and `topaz` for NFC variants).

## Specs

- **SoC:** Qualcomm Snapdragon 685 (`SM6225`)
- **RAM / Storage:** 4/6/8 GB LPDDR4X, 64/128/256 GB UFS 2.2
- **Display:** 6.67" 1080x2400 AMOLED, 120Hz
- **Battery:** 5000 mAh
- **Kernel:** Linux 7.3 (`cronoxremix-7.3.11`)

## Build

Copy [`local_manifests/tapas.xml`](local_manifests/tapas.xml) to `.repo/local_manifests/` and run `repo sync`:

```bash
source build/envsetup.sh
breakfast tapas
m bacon
```

To port to another Android 17 ROM, duplicate [`lineage_tapas.mk`](lineage_tapas.mk), update `AndroidProducts.mk`, and point it at the target ROM common makefile (`device.mk` and `BoardConfig.mk` are kept ROM-agnostic).
