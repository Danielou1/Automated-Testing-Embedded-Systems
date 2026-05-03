#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="${1:-build/tests}"
REPORT_DIR="$BUILD_DIR/coverage"
COBERTURA_XML="$BUILD_DIR/coverage.xml"
HTML_INDEX="$REPORT_DIR/index.html"

rm -f "$COBERTURA_XML"
rm -rf "$REPORT_DIR"
mkdir -p "$REPORT_DIR"

gcovr -r . \
  --object-directory "$BUILD_DIR" \
  --filter 'src/app/' \
  --filter 'src/core/' \
  --exclude 'test/.*' \
  --exclude 'build/.*' \
  --exclude '.*/_deps/.*' \
  --exclude 'st_tree/.*' \
  --cobertura-pretty \
  --cobertura "$COBERTURA_XML"

gcovr -r . \
  --object-directory "$BUILD_DIR" \
  --filter 'src/app/' \
  --filter 'src/core/' \
  --exclude 'test/.*' \
  --exclude 'build/.*' \
  --exclude '.*/_deps/.*' \
  --exclude 'st_tree/.*' \
  --html-details "$HTML_INDEX"

gcovr -r . \
  --object-directory "$BUILD_DIR" \
  --filter 'src/app/' \
  --filter 'src/core/' \
  --exclude 'test/.*' \
  --exclude 'build/.*' \
  --exclude '.*/_deps/.*' \
  --exclude 'st_tree/.*' \
  --fail-under-line 80 \
  --fail-under-branch 60 \
  --txt-summary

printf 'Coverage report: %s\n' "$HTML_INDEX"
printf 'Cobertura report: %s\n' "$COBERTURA_XML"
