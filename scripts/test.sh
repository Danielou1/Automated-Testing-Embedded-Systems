#!/usr/bin/env bash

BUILD_DIR="build/tests"

cmake -B "$BUILD_DIR" -S . -DBUILD_UNIT_TESTING=ON
cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure