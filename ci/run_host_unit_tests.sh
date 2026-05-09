#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="${1:-build/tests}"
JUNIT_XML="$BUILD_DIR/junit.xml"

rm -f "$JUNIT_XML"
find "$BUILD_DIR" -name '*.gcda' -delete

ctest --test-dir "$BUILD_DIR" --output-on-failure --output-junit "$JUNIT_XML"
