#!/usr/bin/env bash
# Erase the persistent config block in flash sector 12 (0x08100000, bank 2).
#
# After this runs, the magic word no longer matches on boot and
# config_load_from_flash() falls through to the CONFIG_FROM_DEFAULT branch,
# so `g_config.*` takes the compile-time defaults from src/app/config.c.
#
# Use between tuning iterations: edit config.c → ./scripts/flash.sh debug
# → ./scripts/wipe_config.sh → reset.
#
# Pre-requisites:
#   - ST-LINK connected
#
# Usage: ./scripts/wipe_config.sh

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OPENOCD_LOG="/tmp/wipe_config_openocd.log"

started_openocd=0
if ! pgrep -x openocd > /dev/null 2>&1; then
    echo "[wipe_config] starting OpenOCD..."
    "$REPO_ROOT/scripts/openocd.sh" > "$OPENOCD_LOG" 2>&1 &
    started_openocd=1
    sleep 2
fi

cleanup() {
    if [[ $started_openocd -eq 1 ]]; then
        echo "[wipe_config] stopping OpenOCD"
        pkill -x openocd 2>/dev/null || true
    fi
}
trap cleanup EXIT

echo "[wipe_config] erasing config sector at 0x08100000..."
# erase_address pads to sector boundaries; 0x4000 covers the 16 KB sector 12.
telnet_cmd() {
    printf '%s\n' "$1" "exit" | nc -q1 localhost 4444 > /dev/null
}
telnet_cmd "reset halt"
telnet_cmd "flash erase_address 0x08100000 0x4000"
telnet_cmd "reset run"

echo "[wipe_config] done. Watch UART for:"
echo "       [INIT] Config using defaults"
