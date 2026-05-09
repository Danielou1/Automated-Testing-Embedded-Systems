#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="${1:-build/tests}"

cmake -B "$BUILD_DIR" -S . \
  -DBUILD_UNIT_TESTING=ON \
  -DENABLE_COVERAGE=ON

cmake --build "$BUILD_DIR"
