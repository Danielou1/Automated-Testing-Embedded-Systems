#!/usr/bin/env bash
set -euo pipefail

SIZE_LIMIT_BYTES=524288
RELEASE_BIN="build/release/weather_station.bin"

release_size_bytes=$(stat -c%s "$RELEASE_BIN")

if [ "$release_size_bytes" -gt "$SIZE_LIMIT_BYTES" ]; then
    printf 'Release binary exceeds limit: %s bytes > %s bytes\n' "$release_size_bytes" "$SIZE_LIMIT_BYTES" >&2
    exit 1
fi

printf 'Release binary OK: %s bytes <= %s bytes\n' "$release_size_bytes" "$SIZE_LIMIT_BYTES"
