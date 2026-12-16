# OplusSensorFeature

A standalone C++ implementation of the OPlus sensor-feature AIDL HAL service.

> **A52s / ColorOS 17 port (HAL-M15, 2026-12-14):** the shipped implementation
> is the clean-room C++ tree in `standalone/` (NDK 27 + AIDL 34) serving the
> donor's **V1** interface (`11597a00…`, txn order from the V1 Java stub).
> All donor backing stores are absent on the A52s, so behavior is the
> donor's missing-backend semantics with no fabricated calibration data;
> `setPhoneMode`'s sysrq dump write is suppressed. The upstream `src/`
> tree is kept reference-only. See `standalone/` and the root project's
> `patches/Decompilation/oplus-sensorfeature/oplus-sensorfeature_V1/RE_SUMMARY.md`.

## What it does

Functionally, sensor-feature is the calibration and raw-data surface for the
platform sensors. The framework asks it for per-sensor calibration data, sensor
configuration and raw samples, and uses it to run factory calibration and to
read or write sensor nodes.

`OplusSensorFeature` registers
`vendor.oplus.hardware.oplusSensor.ISensorFeature` (version 1) with the Android
service manager and serves its nine methods plus the reserved
`getInterfaceVersion` and `getInterfaceHash` transactions. Node-backed reads
and writes are resolved against files present on the target kernel; the
factory-calibration entry points normally found in `libhwm-oplus.so` are
implemented locally, so no OPlus libraries are required.

The binder transport uses the NDK C API. The service links only to
`libbinder_ndk`, `liblog`, `libm`, `libdl`, `libc` and `libc++`; it does not
shadow platform libraries.

## Layout

- `aidl/` — the interface definition. Method order defines transaction codes
  and is load-bearing.
- `include/`, `src/` — the reconstructed `SensorFeature`, JSON parser and
  service entry point.
- `standalone/` — `build.sh` builds the service without an AOSP tree;
  `hwm_local.cpp` supplies the calibration entry points; `dist/` receives the
  stripped AArch64 binary.

## Requirements

- An Android NDK providing `aarch64-linux-android34-clang` and `llvm-strip`.
  Set `NDK` to the NDK root.
- AIDL 34.0.0 (`AIDL`) and AOSP platform binder headers (`BINDER_HEADERS`).
- A platform `libbinder_ndk.so` exporting `AServiceManager_addService` and the
  `ABinderProcess_*` entry points (`LIBBINDER_NDK`).

## Prebuilt

No prebuilt archives are published for this A52s fork — build from source (see below) and stage into the A52s ColorOS 17.0.1 vendor image.

## Build

```bash
NDK=/path/to/android-ndk \
AIDL=/path/to/build-tools/34.0.0/aidl \
BINDER_HEADERS=/path/to/include_platform \
LIBBINDER_NDK=/path/to/platform/libbinder_ndk.so \
  standalone/build.sh
```

The stripped release binary is written to
`standalone/dist/vendor-oplus-hardware-oplusSensor-V1-service`.

## Staging

Copy the built service to
`vendor/bin/hw/vendor-oplus-hardware-oplusSensor-V1-service` in an unpacked
vendor tree. The init rc and VINTF manifest that reference that path are
supplied by the target platform.

## Debug logging

Verbose logging is off by default. All DEBUG/INFO/VERBOSE log calls are gated
by `persist.sys.rianixia.debug`; the vendor alias
`persist.vendor.rianixia.debug` takes precedence when set. `1` or `true`
enables them, unset/`0`/`false` keeps logcat quiet:

    adb shell setprop persist.sys.rianixia.debug 1

Restart the service after changing the property. ERROR/WARN logs for genuine
failures remain unconditional. AIDL methods are unchanged.

---

## Target device & community

Ported for **ColorOS 17.0.1 (Android 17) on the Samsung Galaxy A52s 5G
(`a52sxq`, SM7325)** — clean-room implementation bound to the real A52s
sysfs/hardware nodes; no donor-only nodes and no fabricated values.

**Telegram**
- Main channel: [@CoreXports](https://t.me/CoreXports)
- Discussion group: [@CoreXHubb](https://t.me/CoreXHubb)
