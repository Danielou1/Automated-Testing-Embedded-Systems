include(FetchContent)

# Flag to enable coverage
option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

# Enable Coverage if flag is set
if(ENABLE_COVERAGE)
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

function(add_host_unity_test test_name test_file register_prefix)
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
    )

    target_include_directories(${test_name} PRIVATE
        ${CMAKE_SOURCE_DIR}/test/unit/runners
        ${CMAKE_SOURCE_DIR}/test/unit/mocks

        ${CMAKE_SOURCE_DIR}/src/core
    )

    target_link_libraries(${test_name} PRIVATE
        unity
    )

    add_test(NAME ${test_name} COMMAND $<TARGET_FILE:${test_name}>)
endfunction()

if(TEST_ON_TARGET)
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
    )
    add_compile_definitions(
        STM32F429xx
        UNITY_INCLUDE_CONFIG_H
    )

    add_executable(weather_station_target_unit_tests
        # Test files
        ${CMAKE_SOURCE_DIR}/test/unit/test_unity.c
        ${CMAKE_SOURCE_DIR}/test/unit/dummy_test.c

        # Source files under test
        ${CMAKE_SOURCE_DIR}/src/core/dummy.c

        # Runner and support files
        ${CMAKE_SOURCE_DIR}/test/unit/runners/target.c
        ${CMAKE_SOURCE_DIR}/test/unit/runners/unity_hooks.c
        ${CMAKE_SOURCE_DIR}/test/unit/runners/unity_uart_output.c

        ${TARGET_TEST_INFRA_SOURCES}
    )

    target_include_directories(weather_station_target_unit_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/test/unit/runners
        ${CMAKE_SOURCE_DIR}/test/unit/mocks
        ${CMAKE_SOURCE_DIR}/test/unit/mocks/target

        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/core
        ${CMAKE_SOURCE_DIR}/src/drivers

        ${stm32f4xx_hal_driver_SOURCE_DIR}/Inc
        ${cmsis_core_SOURCE_DIR}/CMSIS/Core/Include
        ${cmsis_device_f4_SOURCE_DIR}/Include
    )

    target_include_directories(unity PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/test/unit/runners>
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src/core>
    )

    target_compile_definitions(unity PUBLIC
        UNITY_INCLUDE_CONFIG_H
    )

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
endif()
