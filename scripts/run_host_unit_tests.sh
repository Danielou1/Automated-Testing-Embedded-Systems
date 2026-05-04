#!/usr/bin/env bash

BUILD_DIR="build/tests/unit/host"

cmake -B "$BUILD_DIR" -S . -DBUILD_UNIT_TESTING=ON -DTEST_ON_TARGET=OFF
cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure