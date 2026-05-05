#!/usr/bin/env bash

BUILD_DIR="build/tests/unit/target"
TOOLCHAIN="cmake/stm32f429.cmake"

cmake -B "$BUILD_DIR" -S . -DBUILD_UNIT_TESTING=ON -DTEST_ON_TARGET=ON -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN"
cmake --build "$BUILD_DIR"