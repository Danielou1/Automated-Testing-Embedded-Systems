#!/usr/bin/env bash
set -euo pipefail

ARTIFACT_DIR="${1:-build/ci}"
mkdir -p "$ARTIFACT_DIR"

scripts/build.sh debug   2>&1 | tee "$ARTIFACT_DIR/build-debug.log"
scripts/build.sh release 2>&1 | tee "$ARTIFACT_DIR/build-release.log"
