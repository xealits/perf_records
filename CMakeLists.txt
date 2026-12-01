cmake_minimum_required(VERSION 3.28..4)
project(perf_records LANGUAGES CXX)
include(CTest)

# the cxx_standard if it is not set by the project user
if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
endif()

# defaults for CMake built-ins that are common for all presets (override if needed)
if(NOT DEFINED CMAKE_EXPORT_COMPILE_COMMANDS)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

if(NOT DEFINED CMAKE_COMPILE_WARNING_AS_ERROR)
    set(CMAKE_COMPILE_WARNING_AS_ERROR ${PROJECT_IS_TOP_LEVEL})
    message(STATUS "${PROJECT_NAME} > CMAKE_COMPILE_WARNING_AS_ERROR ${CMAKE_COMPILE_WARNING_AS_ERROR}")
endif()

option(PERF_RECORDS_BUILD_EXAMPLES "" ${PROJECT_IS_TOP_LEVEL})
option(PERF_RECORDS_BUILD_TESTS "" ${PROJECT_IS_TOP_LEVEL})

# project config setting functions
# first variable name - a cache variable for the project configuration
# the rest (if any) - what the function sets for the project
include(cmake/settings.cmake)

# and IDE-like tasks (user can override them too):
# writing build/.gitignore, .clangd, etc
_perf_records_set_ide_helpers_configs(PERF_RECORDS_IDE_HELPERS)

# default warnings list for the development
_perf_records_set_default_warnings(PERF_RECORDS_WARNING_FLAGS)
message(STATUS "${PROJECT_NAME} > PERF_RECORDS_WARNING_FLAGS ${PERF_RECORDS_WARNING_FLAGS}")

# an option to configure the namespace name with a #define
# default is perf_records
_perf_records_set_namespace_name(PERF_RECORDS_NAMESPACE_NAME PERF_RECORDS_NAMESPACE_NAME_DEFINE)

# use the build-tool to create a header with a map of RAW perf events from Intel's perfmon JSON maps
set(PERF_RECORDS_DUMP_PERFMON "" CACHE STRING "Dump Intel PMU events for the given architecture in perfmon jsons (e.g. GenuineIntel-6-BE)")
if(PERF_RECORDS_DUMP_PERFMON)
    set(GENERATED_HEADER "${CMAKE_CURRENT_LIST_DIR}/include/perf_records/events_map_raw_testing.hpp")
    include(tools/BuildTimeTools.cmake)
    perf_records_setup_dump_perfmon(
        "${CMAKE_CURRENT_LIST_DIR}/intel_perfmon/"
        "${PERF_RECORDS_DUMP_PERFMON}"
        "${GENERATED_HEADER}"
        "perf_events_raw_testing"
        PERFMON_HEADER_TARGET
    )
    message(STATUS "${PROJECT_NAME} > dump perfmon info for CPUID Family-Model ${PERF_RECORDS_DUMP_PERFMON} in ${GENERATED_HEADER} under target ${PERFMON_HEADER_TARGET}")
endif()

# helper targets for the project build
add_library(perf_records_compile_settings INTERFACE)
add_library(perf_records::compile_settings ALIAS perf_records_compile_settings)

if(PERF_RECORDS_WARNING_FLAGS)
    message(STATUS "${PROJECT_NAME} > setting warning flags: ${PERF_RECORDS_WARNING_FLAGS}")
    target_compile_options(perf_records_compile_settings INTERFACE ${PERF_RECORDS_WARNING_FLAGS})
endif()

if(PERF_RECORDS_NAMESPACE_NAME_DEFINE)
    message(STATUS "${PROJECT_NAME} > setting definitions: ${PERF_RECORDS_NAMESPACE_NAME_DEFINE}")
    target_compile_definitions(perf_records_compile_settings INTERFACE ${PERF_RECORDS_NAMESPACE_NAME_DEFINE})
endif()

# main library targets
message(STATUS "${PROJECT_NAME} > in directory ${CMAKE_CURRENT_LIST_DIR} adding include/perf_records")
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/include/perf_records")

if(PERF_RECORDS_BUILD_EXAMPLES)
    message(STATUS "${PROJECT_NAME} > adding examples directory ${CMAKE_CURRENT_LIST_DIR}/examples")
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/examples")
endif()

if(BUILD_TESTING AND PERF_RECORDS_BUILD_TESTS)
    message(STATUS "${PROJECT_NAME} > building tests in ${CMAKE_CURRENT_LIST_DIR}/tests")
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/tests")
endif()
