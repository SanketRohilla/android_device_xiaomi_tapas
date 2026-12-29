# VoltageOS 6.4 (`voltage-17`) — Fix `pm.dexopt.boot` `InitFatalReboot`

## Observed Boot Failure (`console-ramoops-0`)
VoltageOS `vendor/voltage` injects `pm.dexopt.*` properties (`pm.dexopt.boot=verify`, `pm.dexopt.first-boot=quicken`, `pm.dexopt.install=speed-profile`, `pm.dexopt.bg-dexopt=everything`, `pm.dexopt.ab-ota=quicken`) into `PRODUCT_VENDOR_PROPERTIES` (`/vendor/build.prop`).

On Android 17, `init` loads `/vendor/build.prop` as `vendor_init`, which is denied `future_pm_prop`:
```text
avc: denied { set } for property=pm.dexopt.boot scontext=u:r:vendor_init:s0 tcontext=u:object_r:future_pm_prop:s0 tclass=property_service permissive=0
init: Do not have permissions to set 'pm.dexopt.boot' to 'verify' in property file '/vendor/build.prop': SELinux permission check failed
init: InitFatalReboot: signal 6
reboot: Restarting system with command 'recovery'
```

## Device-Tree Fix (Applied in `voltage_tapas.mk`)
`voltage_tapas.mk` moves any `pm.dexopt.%` entries out of `PRODUCT_VENDOR_PROPERTIES` into `PRODUCT_PRODUCT_PROPERTIES` right after inheriting `vendor/voltage/config/common_full_phone.mk`.
(Alternatively, in `vendor/voltage`, move `pm.dexopt.*` from `PRODUCT_VENDOR_PROPERTIES` to `PRODUCT_PRODUCT_PROPERTIES` or `PRODUCT_SYSTEM_PROPERTIES`.)
