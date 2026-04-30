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

# ============================================================
# Unity
# ============================================================

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.1
)

FetchContent_MakeAvailable(unity)

# Add test and source files
add_executable(test_unity
    # Test files
    test_unity.c
    
    # Source files
    ${CMAKE_SOURCE_DIR}/src/core/dummy.c
)

target_include_directories(test_unity PRIVATE
    ${CMAKE_SOURCE_DIR}/src/core
)

target_link_libraries(test_unity PRIVATE
    unity
)

add_test(NAME unit_test_unity COMMAND $<TARGET_FILE:test_unity>)