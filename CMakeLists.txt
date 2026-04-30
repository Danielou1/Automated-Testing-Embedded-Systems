# =============================================================================
# Weather Station – Root CMake Build Configuration
# =============================================================================
# Target Board: STM32F429I-DISC1 Discovery
# Language:     C17
#
# Build configurations (set via -DBUILD_CONFIG=<config>):
#   RELEASE    – Optimised release build (-O2), no debug output
#   DEBUG      – Full debug symbols (-g3 -O0), UART logging enabled
#
# Example:
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/stm32f429.cmake \
#         -DBUILD_CONFIG=RELEASE \
#         -B build -S .
# =============================================================================

cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(weather_station
    VERSION   0.1.0
    LANGUAGES C ASM
)

# ---------------------------------------------------------------------------
# C standard
# ---------------------------------------------------------------------------
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Build configuration selection
# ---------------------------------------------------------------------------
# BUILD_CONFIG must be one of: RELEASE, DEBUG.
# Default to DEBUG if not specified.
if(NOT DEFINED BUILD_CONFIG)
    set(BUILD_CONFIG "DEBUG")
    message(STATUS "BUILD_CONFIG not set – defaulting to DEBUG")
endif()

# Validate
set(VALID_BUILD_CONFIGS RELEASE DEBUG)
if(NOT BUILD_CONFIG IN_LIST VALID_BUILD_CONFIGS)
    message(FATAL_ERROR
        "Invalid BUILD_CONFIG '${BUILD_CONFIG}'. "
        "Must be one of: RELEASE, DEBUG"
    )
endif()

message(STATUS "Build configuration: ${BUILD_CONFIG}")

# Flag to activate unit test build
option(BUILD_UNIT_TESTING "Build unit tests" OFF)

# Flag to enable coverage
option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

if(BUILD_UNIT_TESTING)
    # Enable Coverage if flag is set
    if(ENABLE_COVERAGE)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            add_compile_options(-O0 -g --coverage)
            add_link_options(--coverage)
        else()
            message(FATAL_ERROR "Coverage only supported with GCC/Clang")
        endif()
    endif()

    # Build unit tests
    message(STATUS "Building tests (BUILD_UNIT_TESTING=ON)")
    enable_testing()
    add_subdirectory(test)
else()
    # ---------------------------------------------------------------------------
    # Common compiler flags (applied to ALL targets, including dependencies)
    # ---------------------------------------------------------------------------
    # Note: -Wall -Wextra -Werror are deliberately NOT set globally. They are
    # applied only to our own target below via target_compile_options, so that
    # third-party code (FreeRTOS, HAL, etc.) is not forced through -Werror.
    add_compile_options(
        -fdata-sections
        -ffunction-sections
    )

    # STM32F429xx device define – required by CMSIS and HAL headers
    add_compile_definitions(STM32F429xx)

    # Enable Rev D gyroscope (I3G4250D) support in BSP gyroscope driver
    add_compile_definitions(USE_STM32F429I_DISCOVERY_REVD)

    # ---------------------------------------------------------------------------
    # Per-configuration compiler flags and definitions
    # ---------------------------------------------------------------------------
    if(BUILD_CONFIG STREQUAL "RELEASE")
        # Optimised build, no debug output
        add_compile_options(-O2)
        add_compile_definitions(BUILD_RELEASE)

    elseif(BUILD_CONFIG STREQUAL "DEBUG")
        # Full debug symbols, no optimisation
        add_compile_options(-g3 -O0)
        add_compile_definitions(BUILD_DEBUG)
    endif()

    # UART logging (debug_printf) — independent of BUILD_DEBUG so students can
    # use UART1 for test coverage output without our firmware spamming the line.
    # debug_init() / debug_uart_send() remain available regardless.
    if(BUILD_CONFIG STREQUAL "DEBUG")
        set(UART_LOGGING_DEFAULT ON)
    else()
        set(UART_LOGGING_DEFAULT OFF)
    endif()
    option(UART_LOGGING_ENABLED "Enable debug_printf output over UART1" ${UART_LOGGING_DEFAULT})

    if(UART_LOGGING_ENABLED)
        add_compile_definitions(UART_LOGGING_ENABLED)
    endif()

    # ---------------------------------------------------------------------------
    # Fetch external dependencies
    # ---------------------------------------------------------------------------
    include(cmake/dependencies.cmake)

    # ---------------------------------------------------------------------------
    # Include directories
    # ---------------------------------------------------------------------------
    # Application headers – each subdirectory is added so that includes like
    # #include "bme280.h" work without path prefixes.
    set(APP_INCLUDE_DIRS
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/app
        ${CMAKE_SOURCE_DIR}/src/drivers
        ${CMAKE_SOURCE_DIR}/src/can
        ${CMAKE_SOURCE_DIR}/src/core
    )

    # ---------------------------------------------------------------------------
    # Source files
    # ---------------------------------------------------------------------------
    set(APP_SOURCES
        src/main.c
        src/core/system_clock.c
        src/startup_stm32f429xx.s
        # Core infrastructure
        src/core/debug.c
        src/core/rng.c
        src/core/pid.c
        src/core/reset.c
        # Application logic
        src/app/state_machine.c
        src/app/config.c
        src/app/status.c
        src/app/log.c
        # Hardware drivers
        src/drivers/bme280.c
        src/drivers/gyro.c
        src/drivers/fan.c
        src/drivers/flash.c
        src/drivers/lcd.c
        src/drivers/watchdog.c
        # CAN bus
        src/can/can.c
        src/can/can_tx.c
        src/can/can_rx.c
    )

    # ---------------------------------------------------------------------------
    # HAL driver source files (only modules enabled in stm32f4xx_hal_conf.h)
    # ---------------------------------------------------------------------------
    set(HAL_SOURCES
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rcc.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rcc_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_gpio.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_uart.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_can.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_i2c.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_i2c_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_spi.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_tim.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_tim_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_flash.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_flash_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rng.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_iwdg.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_pwr.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_pwr_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rtc.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rtc_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_cortex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_dma.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_dma_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_ltdc.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_ltdc_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_sdram.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_dma2d.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_ll_fmc.c
    )

    # Bosch BME280 sensor API source (vendor library, relaxed warnings)
    set(BME280_VENDOR_SOURCES
        ${bme280_sensor_api_SOURCE_DIR}/bme280.c
    )

    # CMSIS system source (provides SystemInit called by startup)
    set(CMSIS_SOURCES
        ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/system_stm32f4xx.c
    )

    # ---------------------------------------------------------------------------
    # BSP source files (LCD, SDRAM, ILI9341)
    # ---------------------------------------------------------------------------
    set(BSP_SOURCES
        ${bsp_32f429idiscovery_SOURCE_DIR}/stm32f429i_discovery.c
        ${bsp_32f429idiscovery_SOURCE_DIR}/stm32f429i_discovery_lcd.c
        ${bsp_32f429idiscovery_SOURCE_DIR}/stm32f429i_discovery_sdram.c
        ${bsp_32f429idiscovery_SOURCE_DIR}/stm32f429i_discovery_gyroscope.c
        ${stm32_ili9341_SOURCE_DIR}/ili9341.c
        ${stm32_l3gd20_SOURCE_DIR}/l3gd20.c
        ${stm32_i3g4250d_SOURCE_DIR}/i3g4250d.c
    )

    # NOTE: Font .c files are NOT compiled separately — the BSP LCD source
    # #includes them directly via "../../../Utilities/Fonts/font*.c".

    # ---------------------------------------------------------------------------
    # Executable target
    # ---------------------------------------------------------------------------
    add_executable(${PROJECT_NAME} ${APP_SOURCES} ${HAL_SOURCES} ${BSP_SOURCES} ${BME280_VENDOR_SOURCES} ${CMSIS_SOURCES})

    # Strict warnings only for our own code, not for third-party dependencies
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Werror
    )

    # Relax warnings for third-party HAL/CMSIS/BSP sources
    set_source_files_properties(${HAL_SOURCES} ${BSP_SOURCES} ${BME280_VENDOR_SOURCES} ${CMSIS_SOURCES} PROPERTIES
        COMPILE_OPTIONS "-Wno-error;-Wno-unused-parameter"
    )

    target_include_directories(${PROJECT_NAME} PRIVATE
        ${APP_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}/bsp/fonts
    )

    # ---------------------------------------------------------------------------
    # Link external dependencies
    # ---------------------------------------------------------------------------
    # Assumption: The fetched repositories do not all provide clean CMake targets.
    # We create INTERFACE libraries that expose include paths and, where applicable,
    # source files. This will be refined as application code is written and the
    # actual API surface of each dependency becomes clear.

    # --- CMSIS Core (ARM CMSIS_5 – core_cm4.h, cmsis_gcc.h etc.) ---
    if(DEFINED cmsis_core_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${cmsis_core_SOURCE_DIR}/CMSIS/Core/Include
        )
    endif()

    # --- CMSIS Device F4 (headers only) ---
    if(TARGET cmsis_device_f4 OR DEFINED cmsis_device_f4_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${cmsis_device_f4_SOURCE_DIR}/Include
        )
    endif()

    # --- STM32F4xx HAL Driver ---
    if(TARGET stm32f4xx_hal_driver OR DEFINED stm32f4xx_hal_driver_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${stm32f4xx_hal_driver_SOURCE_DIR}/Inc
        )
        # Assumption: HAL source files will be selectively compiled once a
        # stm32f4xx_hal_conf.h is created for this project.
    endif()

    # --- 32F429I Discovery BSP ---
    if(TARGET bsp_32f429idiscovery OR DEFINED bsp_32f429idiscovery_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${bsp_32f429idiscovery_SOURCE_DIR}
        )
    endif()

    # --- ILI9341 LCD component driver ---
    if(DEFINED stm32_ili9341_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${stm32_ili9341_SOURCE_DIR}
        )
    endif()

    # --- BSP Common (LCD_DrvTypeDef, GYRO_DrvTypeDef) ---
    if(DEFINED stm32_bsp_common_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${stm32_bsp_common_SOURCE_DIR}
        )
    endif()

    # --- L3GD20 gyroscope component driver ---
    if(DEFINED stm32_l3gd20_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${stm32_l3gd20_SOURCE_DIR}
        )
    endif()

    # --- I3G4250D gyroscope component driver (Rev D boards) ---
    if(DEFINED stm32_i3g4250d_SOURCE_DIR)
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${stm32_i3g4250d_SOURCE_DIR}
        )
    endif()

    # --- Bosch BME280 Sensor API ---
    # The vendor header is also named "bme280.h", colliding with our driver header
    # in src/drivers/. Copy it as "bme280_bosch.h" so our code can include both.
    if(TARGET bme280_sensor_api OR DEFINED bme280_sensor_api_SOURCE_DIR)
        set(BOSCH_WRAPPER_DIR "${CMAKE_BINARY_DIR}/bosch_include")
        file(MAKE_DIRECTORY "${BOSCH_WRAPPER_DIR}")
        configure_file(
            "${bme280_sensor_api_SOURCE_DIR}/bme280.h"
            "${BOSCH_WRAPPER_DIR}/bme280_bosch.h"
            COPYONLY
        )
        target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
            ${bme280_sensor_api_SOURCE_DIR}
            ${BOSCH_WRAPPER_DIR}
        )
    endif()

    # --- FreeRTOS Kernel ---
    if(TARGET freertos_kernel)
        target_link_libraries(${PROJECT_NAME} PRIVATE freertos_kernel)
    endif()

    # --- Math library (fabsf used by gyro shock detection) ---
    target_link_libraries(${PROJECT_NAME} PRIVATE m)

    # ---------------------------------------------------------------------------
    # Post-build: generate .hex and .bin for flashing
    # ---------------------------------------------------------------------------
    # Assumption: arm-none-eabi-objcopy is available (set in toolchain file).
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
        COMMAND ${CMAKE_SIZE}    $<TARGET_FILE:${PROJECT_NAME}>
        COMMENT "Generating .hex and .bin images, printing size info"
    )

    # ---------------------------------------------------------------------------
    # Flash target: program the board via ST-LINK
    # ---------------------------------------------------------------------------
    # Requires: stlink tools (st-flash) installed on the host.
    # Usage:    cmake --build build --target flash
    add_custom_target(flash
        COMMAND st-flash --reset write ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.bin 0x08000000
        DEPENDS ${PROJECT_NAME}
        COMMENT "Flashing ${PROJECT_NAME}.bin to STM32F429 via ST-LINK"
    )

endif()
