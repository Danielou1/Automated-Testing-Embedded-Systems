#!/usr/bin/env bash
# Usage: ./scripts/flash.sh [debug|release]  (default: debug)
CONFIG="${1:-debug}"
BUILD_DIR="build/${CONFIG}"

# Bauen (konfiguriert bei Bedarf automatisch)
"$(dirname "$0")/build.sh" "$CONFIG"

# Flashen — nutzt das CMake flash-Target, das DEPENDS hat
cmake --build "$BUILD_DIR" --target flash
