include(FetchContent)

# Flag to enable coverage
option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

# Enable Coverage if flag is set and we're not building for target (coverage on target is complex and not really needed
# because we can run host tests with coverage to get the required coverage information).
if(ENABLE_COVERAGE AND NOT TEST_ON_TARGET)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-O0 -g --coverage)
        add_link_options(--coverage)
    else()
        message(FATAL_ERROR "Coverage only supported with GCC/Clang")
    endif()
endif()

# Flag to switch between host or on target testing
option(TEST_ON_TARGET "Run tests on target platform" OFF)

# ============================================================
# Unity
# ============================================================

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.1
)

FetchContent_MakeAvailable(unity)

# Function to add a host-based Unity test executable with automatic registration of hooks and tests.
function(add_host_unity_test test_name test_file register_prefix)
    # Generate a wrapper C file that defines the required register_hooks and register_tests functions for Unity.
    set(wrapper_file "${CMAKE_CURRENT_BINARY_DIR}/${test_name}_registry.c")

        file(WRITE "${wrapper_file}"
        "void ${register_prefix}_register_hooks(void);
        void ${register_prefix}_register_tests(void);

        void register_hooks(void)
        {
            ${register_prefix}_register_hooks();
        }

        void register_tests(void)
        {
            ${register_prefix}_register_tests();
        }
    ")

    add_executable(${test_name}
        ${CMAKE_SOURCE_DIR}/test/unit/runners/host.c
        ${CMAKE_SOURCE_DIR}/test/unit/runners/unity_hooks.c
        ${wrapper_file}
        ${test_file}
        ${ARGN}

        # Mock implementations for host tests
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/hw_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/host/hal_gpio_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/host/hal_uart_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/host/hal_tim_mock.c
    )

    target_include_directories(${test_name} PRIVATE
        ${CMAKE_SOURCE_DIR}/test/unit/runners
        ${CMAKE_SOURCE_DIR}/test/unit/mocks
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/host

        ${CMAKE_SOURCE_DIR}/src/core
        ${CMAKE_SOURCE_DIR}/src/drivers
    )

    target_link_libraries(${test_name} PRIVATE
        unity
        m
    )

    add_test(NAME ${test_name} COMMAND $<TARGET_FILE:${test_name}>)
endfunction()

if(TEST_ON_TARGET)
    # ---------------------------------------------------------------------------
    # Target-based Unity tests
    # ---------------------------------------------------------------------------

    # Include required dependencies for target tests (excerpted from the depenencies used for the 
    # main firmware build, but only the ones needed for the test infrastructure and running tests on target).
    include(${CMAKE_SOURCE_DIR}/cmake/dependencies_target_unit_tests.cmake)

    set(TARGET_TEST_INFRA_SOURCES
        ${CMAKE_SOURCE_DIR}/src/startup_stm32f429xx.s
        ${CMAKE_SOURCE_DIR}/src/core/system_clock.c
        ${CMAKE_SOURCE_DIR}/src/core/debug.c
        ${cmsis_device_f4_SOURCE_DIR}/Source/Templates/system_stm32f4xx.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_rcc.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_gpio.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_uart.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_cortex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_pwr.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_pwr_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_dma.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_dma_ex.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_tim.c
        ${stm32f4xx_hal_driver_SOURCE_DIR}/Src/stm32f4xx_hal_tim_ex.c
    )

    add_compile_definitions(
        STM32F429xx
        UNITY_INCLUDE_CONFIG_H
    )

    add_executable(weather_station_target_unit_tests
        # Test files
        ${CMAKE_SOURCE_DIR}/test/unit/test_unity.c
        ${CMAKE_SOURCE_DIR}/test/unit/dummy_test.c
        ${CMAKE_SOURCE_DIR}/test/unit/debug.c
        ${CMAKE_SOURCE_DIR}/test/unit/gyro_test.c
        ${CMAKE_SOURCE_DIR}/test/unit/drivers/fan_test.c

        # Source files under test
        ${CMAKE_SOURCE_DIR}/src/core/dummy.c
        ${CMAKE_SOURCE_DIR}/src/drivers/gyro.c
        ${CMAKE_SOURCE_DIR}/src/drivers/fan.c

        # Runner and support files
        ${CMAKE_SOURCE_DIR}/test/unit/runners/target.c
        ${CMAKE_SOURCE_DIR}/test/unit/runners/unity_hooks.c
        ${CMAKE_SOURCE_DIR}/test/unit/runners/unity_uart_output.c

        # Infrastructure files needed to run on target (startup, HAL, system clock, debug, etc.)
        ${TARGET_TEST_INFRA_SOURCES}
    )

    target_include_directories(weather_station_target_unit_tests PRIVATE
        # Include directories for test files, source files under test, and runner/support files
        ${CMAKE_SOURCE_DIR}/test/unit/runners
        ${CMAKE_SOURCE_DIR}/test/unit/mocks
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target

        # Include directories for source files under test and infrastructure (HAL, CMSIS, etc.)
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/core
        ${CMAKE_SOURCE_DIR}/src/drivers

        ${stm32f4xx_hal_driver_SOURCE_DIR}/Inc
        ${cmsis_core_SOURCE_DIR}/CMSIS/Core/Include
        ${cmsis_device_f4_SOURCE_DIR}/Include
    )

    # Add mock implementations
    target_sources(weather_station_target_unit_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/hw_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target/hal_gpio_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target/hal_uart_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target/hal_tim_mock.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target/bsp_mock.c
    )

    # Add compile definition to enable target mock implementations in the HAL when building target tests.
    target_compile_definitions(weather_station_target_unit_tests PRIVATE HAL_MOCK_USE_WRAP)

    # Wrap HAL and BSP functions to allow for mock implementations when running on target.
    target_link_options(weather_station_target_unit_tests PRIVATE
        -Wl,--wrap=HAL_UART_Init
        -Wl,--wrap=HAL_UART_Transmit
        -Wl,--wrap=HAL_GPIO_Init
        -Wl,--wrap=BSP_GYRO_Init
        -Wl,--wrap=BSP_GYRO_GetXYZ
        -Wl,--wrap=HAL_TIM_PWM_Init
        -Wl,--wrap=HAL_TIM_PWM_ConfigChannel
        -Wl,--wrap=HAL_TIM_PWM_Start
        -Wl,--wrap=HAL_TIM_IC_Init
        -Wl,--wrap=HAL_TIM_IC_ConfigChannel
        -Wl,--wrap=HAL_TIM_IC_Start_IT
        -Wl,--wrap=HAL_TIM_ReadCapturedValue
        -Wl,--wrap=HAL_TIM_IRQHandler
        -Wl,--wrap=HAL_GetTick
    )

    # Enable Unity's configuration header for target tests, which redirects output to UART and allows for hook registration.
    target_include_directories(unity PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/test/unit/runners>
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src/core>
    )

    target_compile_definitions(unity PUBLIC
        UNITY_INCLUDE_CONFIG_H
    )

    # Link Unity and any other required libraries (e.g., HAL, CMSIS) for the target test executable.
    target_link_libraries(weather_station_target_unit_tests PRIVATE
        unity
    )

    # ---------------------------------------------------------------------------
    # Post-build: generate .hex and .bin for flashing
    # ---------------------------------------------------------------------------
    # Assumption: arm-none-eabi-objcopy is available (set in toolchain file).
     add_custom_command(TARGET weather_station_target_unit_tests POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:weather_station_target_unit_tests>
            weather_station_target_unit_tests.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:weather_station_target_unit_tests>
            weather_station_target_unit_tests.bin
        COMMAND ${CMAKE_SIZE}
            $<TARGET_FILE:weather_station_target_unit_tests>
        COMMENT "Generating .hex and .bin images, printing size info"
    )

    # ---------------------------------------------------------------------------
    # Flash target: program the board via ST-LINK
    # ---------------------------------------------------------------------------
    # Requires: stlink tools (st-flash) installed on the host.
    # Usage:    cmake --build build --target flash_target_unit_tests
    add_custom_target(flash_target_unit_tests
        COMMAND st-flash --reset write
            ${CMAKE_BINARY_DIR}/test/unit/weather_station_target_unit_tests.bin 0x08000000
        DEPENDS weather_station_target_unit_tests
        COMMENT "Flashing weather_station_target_unit_tests.bin to STM32F429 via ST-LINK"
    )

else()
    # ---------------------------------------------------------------------------
    # Host-based Unity tests
    # ---------------------------------------------------------------------------

    # Add host-based Unity tests using the add_host_unity_test function, which generates the 
    # necessary registry wrapper and links against Unity.
    add_host_unity_test(test_unity
        test_unity.c
        test_unity
        ${CMAKE_SOURCE_DIR}/src/core/dummy.c
    )

    add_host_unity_test(unit_test_dummy
        dummy_test.c
        dummy
        ${CMAKE_SOURCE_DIR}/src/core/dummy.c
    )
    
    add_host_unity_test(unit_test_debug
        debug.c
        debug
        ${CMAKE_SOURCE_DIR}/src/core/debug.c
    )

    add_host_unity_test(unit_test_gyro
        gyro_test.c
        gyro
        ${CMAKE_SOURCE_DIR}/src/drivers/gyro.c
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/host/bsp_mock.c
    )

    add_host_unity_test(unit_test_fan
        drivers/fan_test.c
        fan
        ${CMAKE_SOURCE_DIR}/src/drivers/fan.c
    )
endif()
