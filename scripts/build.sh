#!/usr/bin/env bash
# Usage: ./scripts/build.sh [debug|release]  (default: debug)
# Override logging: delete build dir, then
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/stm32f429.cmake \
#         -DBUILD_CONFIG=DEBUG -DUART_LOGGING_ENABLED=OFF \
#         -B build/debug -S .
CONFIG="${1:-debug}"
BUILD_DIR="build/${CONFIG}"
TOOLCHAIN="cmake/stm32f429.cmake"

# Configure nur wenn nötig (Build-Dir existiert noch nicht)
if [ ! -d "$BUILD_DIR" ]; then
    cmake -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
          -DBUILD_CONFIG="${CONFIG^^}" \
          -B "$BUILD_DIR" -S .
fi

cmake --build "$BUILD_DIR"
