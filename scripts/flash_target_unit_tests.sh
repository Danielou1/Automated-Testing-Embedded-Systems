#!/usr/bin/env bash
BUILD_DIR="build/tests/unit/target"

# Bauen der traget unit tests
"$(dirname "$0")/build_target_unit_tests.sh"

# Flashen — nutzt das CMake flash-Target, das DEPENDS hat
cmake --build "$BUILD_DIR" --target flash_target_unit_tests

