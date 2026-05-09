cmake_minimum_required(VERSION 3.15)
# Unit Tests for the weather station project.
add_subdirectory(unit)

# Other test types
project(build_all_tests VERSION 1.0
    DESCRIPTION "builds all tests listed as add_subdirectory"
    LANGUAGES C CXX ASM)
    
add_subdirectory(system_states_and_transitions)