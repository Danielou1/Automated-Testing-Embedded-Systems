#!/usr/bin/env bash
set -euo pipefail

ARTIFACT_DIR="${1:-build/ci}"
mkdir -p "$ARTIFACT_DIR"

# Force relink so the memory-usage table appears in the log even on cached
# incremental builds (collect_build_metrics.sh parses it).
rm -f build/debug/weather_station build/release/weather_station

scripts/build.sh debug   2>&1 | tee "$ARTIFACT_DIR/build-debug.log"
scripts/build.sh release 2>&1 | tee "$ARTIFACT_DIR/build-release.log"
