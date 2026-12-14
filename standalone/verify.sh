#!/usr/bin/env bash
# Offline verification of the built SensorFeature HAL binary and packaging.
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN="${1:-$HERE/dist/vendor/bin/hw/vendor-oplus-hardware-oplusSensor-V1-service}"
MAN="$HERE/dist/vendor/etc/vintf/manifest/manifest_oplusSensor_aidl.xml"
RC="$HERE/dist/vendor/etc/init/vendor.oplus.hardware.oplusSensor-V1-service.rc"
GEN_H="$HERE/build/aidl_gen/aidl/vendor/oplus/hardware/oplusSensor/ISensorFeature.h"

fail=0
check() { # check <description> <command...>
    local desc="$1"; shift
    if "$@" >/dev/null 2>&1; then echo "PASS  $desc"; else echo "FAIL  $desc"; fail=1; fi
}
has_string() { # has_string <file> <needle>
    # grep -F (not -q): with pipefail, -q's early exit can SIGPIPE strings.
    strings -a "$1" | grep -F -- "$2" >/dev/null
}

READELF="$(command -v llvm-readelf || command -v readelf || true)"

echo "== artifacts =="
ls -l "$BIN"
file "$BIN"
check "binary is AArch64 PIE" bash -c "file '$BIN' | grep -q 'ELF 64-bit LSB pie executable, ARM aarch64'"
check "uses Android linker64" bash -c "file '$BIN' | grep -q '/system/bin/linker64'"

echo "== dynamic dependencies (strict LL-NDK) =="
ALLOWED=" libc.so libdl.so libm.so liblog.so libbinder_ndk.so "
NEEDED=""
if [ -n "$READELF" ]; then
    NEEDED="$("$READELF" -d "$BIN" 2>/dev/null | awk '/NEEDED/ {gsub(/[\[\]]/,"",$NF); print $NF}')"
fi
echo "oplusSensor: $NEEDED"
for lib in $NEEDED; do
    case "$ALLOWED" in
        *" $lib "*) check "$lib is LL-NDK / bionic core" true ;;
        *) check "$lib is LL-NDK / bionic core" false ;;
    esac
done
check "does not link libc++.so (static libc++)" bash -c "! ('$READELF' -d '$BIN' 2>/dev/null | grep -q 'libc++')"

echo "== donor identity strings =="
for needle in \
    "vendor.oplus.hardware.oplusSensor.ISensorFeature" \
    "11597a0080b32caa5e6b8494d84965bb46d77eb6" \
    "SensorFeature" \
    "vendor.oplus.hardware.oplusSensor-V1-service" \
    "getSensorCalibrationData sensor_type=%d" \
    "invalid cali_data" \
    "not support this node"; do
    check "binary carries: $needle" has_string "$BIN" "$needle"
done

echo "== generated AIDL constants =="
check "generated ISensorFeature declares version 1" grep -q 'version = 1' "$GEN_H"
check "generated ISensorFeature declares donor hash" grep -q '11597a0080b32caa5e6b8494d84965bb46d77eb6' "$GEN_H"

echo "== rc (donor shape, documented deviations) =="
check "rc service name" grep -q '^service vendor.oplusSensor-aidl-1 ' "$RC"
check "rc class hal" grep -q '^    class hal$' "$RC"
check "rc interface aidl line" grep -q 'interface aidl vendor.oplus.hardware.oplusSensor.ISensorFeature/default' "$RC"
check "rc points at /vendor/bin/hw" grep -q '^service vendor.oplusSensor-aidl-1 /vendor/bin/hw/' "$RC"

echo "== donor-exact VINTF manifest =="
check "manifest name" grep -q '<name>vendor.oplus.hardware.oplusSensor</name>' "$MAN"
check "manifest version 1" grep -q '<version>1</version>' "$MAN"
check "manifest fqname" grep -q '<fqname>ISensorFeature/default</fqname>' "$MAN"

if [ "$fail" -ne 0 ]; then
    echo "VERIFY FAILED"
    exit 1
fi
echo "VERIFY OK"
