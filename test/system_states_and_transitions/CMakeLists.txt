cmake_minimum_required(VERSION 3.15)

project(system_states_and_transitions.bin VERSION 1.0
    DESCRIPTION "tests for system states and transitions"
    LANGUAGES C CXX ASM)

add_executable(${PROJECT_NAME} src/main.c)
target_include_directories(${PROJECT_NAME} PRIVATE include)