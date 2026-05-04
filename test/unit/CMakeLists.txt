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

if (TEST_ON_TARGET)
    set(TEST_RUNNER
        ${CMAKE_SOURCE_DIR}/test/unit/runners/target.c
    )
else()
    set(TEST_RUNNER
        ${CMAKE_SOURCE_DIR}/test/unit/runners/host.c
    )
endif()

function(add_unity_test test_name test_file)
    add_executable(${test_name}
        ${TEST_RUNNER}
        ${test_file}
        ${ARGN}
    )

    target_include_directories(${test_name} PRIVATE
        ${CMAKE_SOURCE_DIR}/src/core
    )

    target_link_libraries(${test_name} PRIVATE
        unity
    )

    add_test(NAME ${test_name} COMMAND $<TARGET_FILE:${test_name}>)
endfunction()

add_unity_test(test_unity
    test_unity.c
    ${CMAKE_SOURCE_DIR}/src/core/dummy.c
)

add_unity_test(unit_test_dummy
    dummy_test.c
    ${CMAKE_SOURCE_DIR}/src/core/dummy.c
)
