#!/usr/bin/env bash

BUILD_DIR="build/tests/unit/host"

cmake -B "$BUILD_DIR" -S . \
  -DBUILD_UNIT_TESTING=ON \
  -DENABLE_COVERAGE=ON

cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure 

gcovr -r . \
  --exclude 'test/.*' \
  --exclude 'build/.*' \
  --exclude '.*/_deps/.*' \
  --html --html-details \
  -o "$BUILD_DIR/coverage.html"

echo "Coverage report: $BUILD_DIR/coverage.html"