#!/usr/bin/env bash
# Provision a fresh weather-station device.
#
# Currently performs one bootstrap step: writes a valid ConfigFlashBlock_t
# into flash sector 12 (0x08100000) by calling config_save_to_flash() on
# the running firmware via GDB. After this runs once, subsequent boots
# take the CONFIG_FROM_FLASH branch in config_load_from_flash() and emit
# "[INIT] Config loaded from flash" instead of "[INIT] Config using defaults".
#
# Add further per-device setup steps (CAN ID assignment, calibration,
# etc.) here as they are needed.
#
# Pre-requisites:
#   - Debug firmware already flashed (./scripts/flash.sh debug)
#   - ST-LINK connected
#
# Usage: ./scripts/provision_device.sh

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ELF="$REPO_ROOT/build/debug/weather_station"
GDB="${GDB:-gdb-multiarch}"
OPENOCD_LOG="/tmp/provision_device_openocd.log"

if [[ ! -f "$ELF" ]]; then
    echo "ERROR: $ELF not found. Build debug firmware first: ./scripts/build.sh debug" >&2
    exit 1
fi

started_openocd=0
if ! pgrep -x openocd > /dev/null 2>&1; then
    echo "[provision] starting OpenOCD..."
    "$REPO_ROOT/scripts/openocd.sh" > "$OPENOCD_LOG" 2>&1 &
    started_openocd=1
    sleep 2
fi

cleanup() {
    if [[ $started_openocd -eq 1 ]]; then
        echo "[provision] stopping OpenOCD"
        pkill -x openocd 2>/dev/null || true
    fi
}
trap cleanup EXIT

echo "[provision] connecting GDB and calling config_save_to_flash()..."
"$GDB" --batch \
    -ex "file $ELF" \
    -ex "target extended-remote localhost:3333" \
    -ex "monitor halt" \
    -ex "set \$rc = config_save_to_flash()" \
    -ex "printf \"[provision] config_save_to_flash returned %d\\n\", \$rc" \
    -ex "x/4xb 0x08100000" \
    -ex "monitor reset run" \
    -ex "disconnect" \
    -ex "quit"

echo "[provision] done. Power-cycle or reset the board and watch UART for:"
echo "       [INIT] Config loaded from flash"
