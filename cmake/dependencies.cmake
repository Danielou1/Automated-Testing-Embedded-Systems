# =============================================================================
# External Dependencies (FetchContent)
# =============================================================================
# All third-party dependencies are fetched at configure time via FetchContent.
# Each dependency uses GIT_SHALLOW TRUE to minimise clone time.
#
# Dependencies:
#   1. FreeRTOS Kernel   – Real-time operating system (integration in later iteration)
#   2. STM32F4xx HAL     – ST Hardware Abstraction Layer drivers
#   3. CMSIS Device F4   – ARM CMSIS device headers for STM32F4
#   4. 32F429I Discovery BSP – Board Support Package for STM32F429I-DISC1
#   5. Bosch BME280 API  – Driver for BME280 temperature/humidity/pressure sensor
# =============================================================================

include(FetchContent)

# ---------------------------------------------------------------------------
# 1. FreeRTOS Kernel
# ---------------------------------------------------------------------------
# FreeRTOS requires a freertos_config INTERFACE target that points to the
# directory containing FreeRTOSConfig.h. We provide a minimal placeholder
# config under src/config/. It must be tailored when RTOS integration begins.
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM
    INTERFACE
        ${CMAKE_SOURCE_DIR}/src
)

# The FreeRTOS kernel port is selected via FREERTOS_PORT. For the STM32F429
# (Cortex-M4F) with GCC, the correct port is GCC_ARM_CM4F.
set(FREERTOS_PORT "GCC_ARM_CM4F" CACHE STRING "FreeRTOS port" FORCE)
set(FREERTOS_HEAP "4" CACHE STRING "FreeRTOS heap implementation" FORCE)

FetchContent_Declare(
    freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG        V11.1.0
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 2. STM32F4xx HAL Driver
# ---------------------------------------------------------------------------
FetchContent_Declare(
    stm32f4xx_hal_driver
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32f4xx-hal-driver.git
    GIT_TAG        v1.8.3
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 3a. CMSIS Core (ARM CMSIS_5 – provides core_cm4.h etc.)
# ---------------------------------------------------------------------------
FetchContent_Declare(
    cmsis_core
    GIT_REPOSITORY https://github.com/ARM-software/CMSIS_5.git
    GIT_TAG        5.9.0
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 3b. CMSIS Device F4
# ---------------------------------------------------------------------------
FetchContent_Declare(
    cmsis_device_f4
    GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis-device-f4.git
    GIT_TAG        v2.6.9
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 4–7. BSP ecosystem (Discovery BSP + ILI9341 + BSP Common)
# ---------------------------------------------------------------------------
# The BSP LCD code uses relative #includes that assume the STM32CubeF4 monorepo
# layout.  We replicate that tree under ${ST_TREE} using SOURCE_DIR so every
# relative path resolves naturally — no symlinks needed.
#
#   st_tree/
#   ├── Drivers/BSP/
#   │   ├── STM32F429I-Discovery/   ← bsp_32f429idiscovery
#   │   └── Components/
#   │       ├── ili9341/            ← stm32_ili9341
#   │       └── Common/             ← stm32_bsp_common
#   └── Utilities/Fonts/            ← copied from src/bsp/fonts/

set(ST_TREE "${CMAKE_BINARY_DIR}/st_tree")

FetchContent_Declare(
    bsp_32f429idiscovery
    GIT_REPOSITORY https://github.com/STMicroelectronics/32f429idiscovery-bsp.git
    GIT_TAG        v2.1.8
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ST_TREE}/Drivers/BSP/STM32F429I-Discovery"
)

# ---------------------------------------------------------------------------
# 5. Bosch BME280 Sensor API
# ---------------------------------------------------------------------------
FetchContent_Declare(
    bme280_sensor_api
    GIT_REPOSITORY https://github.com/boschsensortec/BME280_SensorAPI.git
    # Assumption: Tag format in this repo uses "bme280_" prefix (not plain "v3.5.0").
    GIT_TAG        bme280_v3.5.1
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    stm32_ili9341
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32-ili9341.git
    GIT_TAG        v1.0.3
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ST_TREE}/Drivers/BSP/Components/ili9341"
)

FetchContent_Declare(
    stm32_bsp_common
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32-bsp-common.git
    GIT_TAG        v5.0.0
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ST_TREE}/Drivers/BSP/Components/Common"
)

FetchContent_Declare(
    stm32_l3gd20
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32-l3gd20.git
    GIT_TAG        v2.0.2
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ST_TREE}/Drivers/BSP/Components/l3gd20"
)

FetchContent_Declare(
    stm32_i3g4250d
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32-i3g4250d.git
    GIT_TAG        v1.0.1
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${ST_TREE}/Drivers/BSP/Components/i3g4250d"
)

# ---------------------------------------------------------------------------
# Make all dependencies available
# ---------------------------------------------------------------------------
FetchContent_MakeAvailable(
    freertos_kernel
    stm32f4xx_hal_driver
    cmsis_core
    cmsis_device_f4
    bsp_32f429idiscovery
    bme280_sensor_api
    stm32_ili9341
    stm32_bsp_common
    stm32_l3gd20
    stm32_i3g4250d
)

# Copy font files into the expected monorepo location.
# BSP LCD #includes "../../../Utilities/Fonts/fonts.h" (and the .c files).
file(COPY "${CMAKE_SOURCE_DIR}/bsp/fonts/"
     DESTINATION "${ST_TREE}/Utilities/Fonts")
