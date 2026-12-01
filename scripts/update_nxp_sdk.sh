#!/usr/bin/env bash
#
# Refresh ext/nxp/ from a full MCUXpresso SDK checkout.
#
# ext/nxp/ is a curated, UNMODIFIED subset of the NXP SDK. Never edit files
# under ext/nxp/ by hand; change this script and re-run it instead.
#
# Usage: scripts/update_nxp_sdk.sh [path/to/mcuxsdk]   (default: vendor/mcuxsdk)
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK="$(cd "${1:-$ROOT/vendor/mcuxsdk}" && pwd)"
OUT="$ROOT/ext/nxp"

DEVICE_FAMILY="RT/RT1060"
DEVICE="MIMXRT1062"
DEV_DIR="$SDK/devices/$DEVICE_FAMILY/$DEVICE"

# Peripheral drivers to vendor, as paths relative to $SDK/drivers.
# Add to this list as hal grows.
DRIVERS=(
    common/fsl_common.c
    common/fsl_common.h
    common/fsl_common_arm.c
    common/fsl_common_arm.h
    cache/armv7-m7/fsl_cache.c
    cache/armv7-m7/fsl_cache.h
    igpio/fsl_gpio.c
    igpio/fsl_gpio.h
    lpuart/fsl_lpuart.c
    lpuart/fsl_lpuart.h
    lpspi/fsl_lpspi.c
    lpspi/fsl_lpspi.h
    lpi2c/fsl_lpi2c.c
    lpi2c/fsl_lpi2c.h
    pit/fsl_pit.c
    pit/fsl_pit.h
    gpt/fsl_gpt.c
    gpt/fsl_gpt.h
    qtmr_1/fsl_qtmr.c
    qtmr_1/fsl_qtmr.h
    flexpwm/fsl_flexpwm.c
    flexpwm/fsl_flexpwm.h
    enc/fsl_enc.c
    enc/fsl_enc.h
    xbara/fsl_xbara.c
    xbara/fsl_xbara.h
)

# Device-specific drivers, relative to $DEV_DIR/drivers.
DEVICE_DRIVERS=(
    fsl_clock.c
    fsl_clock.h
    fsl_iomuxc.h
)

# Device headers and system file, relative to $DEV_DIR.
DEVICE_FILES=(
    "$DEVICE.h"
    "${DEVICE}_COMMON.h"
    "${DEVICE}_features.h"
    fsl_device_registers.h
    "system_$DEVICE.c"
    "system_$DEVICE.h"
)

[[ -d "$DEV_DIR" ]] || { echo "error: $DEV_DIR not found (is '$SDK' an MCUXpresso SDK?)" >&2; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT"/{CMSIS/Include,device/periph,drivers,xip}

# CMSIS core (Cortex-M7 needs core_cm7.h plus the shared m-profile headers).
CMSIS="$SDK/arch/arm/CMSIS"
cp "$CMSIS"/Core/Include/{cmsis_compiler.h,cmsis_gcc.h,cmsis_version.h,core_cm7.h} "$OUT/CMSIS/Include/"
cp -r "$CMSIS/Core/Include/m-profile" "$OUT/CMSIS/Include/"

# Device headers, peripheral register headers, system init.
for f in "${DEVICE_FILES[@]}"; do cp "$DEV_DIR/$f" "$OUT/device/"; done
cp "$SDK/devices/$DEVICE_FAMILY"/periph/PERI_*.h "$OUT/device/periph/"

# Drivers (flattened).
for f in "${DRIVERS[@]}";        do cp "$SDK/drivers/$f"       "$OUT/drivers/"; done
for f in "${DEVICE_DRIVERS[@]}"; do cp "$DEV_DIR/drivers/$f"   "$OUT/drivers/"; done

# XIP boot header (IVT + boot data). RT1060 reuses the RT1050 implementation.
cp "$SDK/devices/RT/RT1050/MIMXRT1052/xip"/fsl_flexspi_nor_boot.{c,h} "$OUT/xip/"

# FlexSPI NOR configuration block types (flexspi_nor_config_t, LUT macros).
# Shipped only with the EVK board examples, but generic to the RT10xx boot ROM;
# the board-specific config data lives in src/init/imxrt1062/.
cp "$SDK/examples/_boards/evkcmimxrt1060/xip/evkcmimxrt1060_flexspi_nor_config.h" "$OUT/xip/"

# Licenses and provenance.
cp "$SDK/COPYING-BSD-3"        "$OUT/LICENSE-BSD-3"
cp "$CMSIS/LICENSE.txt"        "$OUT/CMSIS/LICENSE-Apache-2.0"
{
    echo "MCUXpresso SDK subset, copied unmodified by scripts/update_nxp_sdk.sh"
    echo
    cat "$SDK/MCUX_VERSION"
    if [[ -e "$SDK/.git" ]]; then
        echo "GIT_COMMIT = $(git -C "$SDK" rev-parse HEAD)"
    fi
} > "$OUT/VERSION"

echo "ext/nxp updated from $SDK ($(du -sh "$OUT" | cut -f1))"
