# LunarisAOSP 16.2 (`frameworks/native`) — Soft-Fail Protected Blur Preallocation

## Observed Boot Failure (`surfaceflinger` abort at Mi logo)
When booting `Lunaris-AOSP-tapas-Community-3.15-GMS-2026122715.zip` with Widevine L1 (`ro.surface_flinger.protected_contents=true`), `/sys/fs/pstore/pmsg-ramoops-0` captured `surfaceflinger` aborting inside `KawaseBlurDualFilterV2::preallocateBuffers()`:

```text
Failed to preallocate protected GraphicBuffer for intermediate blur surface: 5 (Unknown error -5). Is protected memory supported? (i:0, 528x528, RGBA_8888, usage:0x4300)
```

## Requirements
- **Keep `ro.surface_flinger.protected_contents=true` untouched** (Widevine L1 must remain enabled).
- Also ensure the device tree Part B SEPolicy commit (`qcom,secure-pixel` & `qcom,secure-cdsp` labels + `hal_graphics_allocator_default` permissions) is included in vendor so `GRALLOC_USAGE_PROTECTED` allocations succeed cleanly on kernel `7.3.11`.

## Proposed ROM-Side Patch (`frameworks/native`)
File: `frameworks/native/libs/renderengine/skia/filters/KawaseBlurDualFilterV2.cpp`
Function: `KawaseBlurDualFilterV2::preallocateBuffers()`

> Note: Line context below is a structural draft — match exact variable names against your checked-out `frameworks/native` before applying.

Instead of calling `LOG_ALWAYS_FATAL(...)` when allocating an intermediate protected blur `GraphicBuffer` (`usage: 0x4300` / `GRALLOC_USAGE_PROTECTED`) fails, log a warning, clear any partially allocated protected blur buffer list so protected surfaces gracefully skip blur (rendering solid/dimmed behind protected layers), and continue booting cleanly:

```cpp
// Inside KawaseBlurDualFilterV2::preallocateBuffers()
if (err != OK /* or status != NO_ERROR */) {
    if (isProtected) {
        ALOGW("Skipping protected blur intermediate buffer preallocation (%dx%d, usage:0x%x): %d",
              width, height, usage, err);
        mProtectedIntermediateBuffers.clear();
        return;
    }
    LOG_ALWAYS_FATAL("Failed to preallocate GraphicBuffer for intermediate blur surface: %d", err);
}
```
