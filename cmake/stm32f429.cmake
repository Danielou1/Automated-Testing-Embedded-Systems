# =============================================================================
# STM32F429 Cross-Compilation Toolchain File
# =============================================================================
# Target: STM32F429ZITx (ARM Cortex-M4 with FPU)
# Board:  STM32F429I-DISC1 Discovery
#
# Usage:
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/stm32f429.cmake -DBUILD_CONFIG=RELEASE ..
# =============================================================================

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# ---------------------------------------------------------------------------
# Toolchain binaries
# ---------------------------------------------------------------------------
# Assumption: arm-none-eabi-gcc is available on PATH. If installed in a
# non-standard location, set ARM_TOOLCHAIN_PATH before invoking CMake.
set(TOOLCHAIN_PREFIX "arm-none-eabi-")

set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_OBJCOPY      ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_OBJDUMP      ${TOOLCHAIN_PREFIX}objdump)
set(CMAKE_SIZE         ${TOOLCHAIN_PREFIX}size)

# Tell CMake not to try running test binaries on the host
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ---------------------------------------------------------------------------
# CPU / FPU flags for Cortex-M4 with hardware single-precision FPU
# ---------------------------------------------------------------------------
set(CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

set(CMAKE_C_FLAGS_INIT   "${CPU_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "${CPU_FLAGS}")

# ---------------------------------------------------------------------------
# Linker configuration
# ---------------------------------------------------------------------------
# Assumption: The linker script STM32F429ZITx_FLASH.ld is a placeholder and
# must be replaced with the actual linker script for the target MCU before
# a successful link step is possible.
set(LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/cmake/STM32F429ZITx_FLASH.ld")

# WS-REQ-NFR-020 - --print-memory-usage exposes flash/RAM usage for both configs
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "${CPU_FLAGS} -T${LINKER_SCRIPT} -Wl,--gc-sections,--print-memory-usage -specs=nosys.specs -specs=nano.specs -u _printf_float"
)

# ---------------------------------------------------------------------------
# Search path configuration for cross-compilation
# ---------------------------------------------------------------------------
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
