cmake_minimum_required(VERSION 3.28..4)
project(perf_records LANGUAGES CXX)

# the cxx_standard if it is not set by the project user
if (NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 23)
endif()

# common CMake defaults (override if needed)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "")
set(CMAKE_COMPILE_WARNING_AS_ERROR ${PROJECT_IS_TOP_LEVEL} CACHE BOOL "")
message(STATUS "${PROJECT_NAME} > CMAKE_COMPILE_WARNING_AS_ERROR ${CMAKE_COMPILE_WARNING_AS_ERROR}")

# project config setting functions
# first variable - user input
# the rest (if any) - what the function defines for the project
include(cmake/settings.cmake)

# and IDE-like tasks (user can override them too):
# writing build/.gitignore, .clangd, etc
_perf_records_set_ide_helpers_configs(perf_records_IDE_HELPERS)

# default warnings list for the development
_perf_records_set_default_warnings(perf_records_WARNING_FLAGS)
message(STATUS "${PROJECT_NAME} > perf_records_WARNING_FLAGS ${perf_records_WARNING_FLAGS}")

# an option to configure the namespace name with a #define
# default is perf_records
_perf_records_set_namespace_name(perf_records_NAMESPACE_NAME perf_records_NAMESPACE_NAME_DEFINE)

# use the build-tool to create a header with a map of RAW perf events from Intel's perfmon JSON maps
set(perf_records_dump_perfmon "" CACHE STRING "Dump Intel PMU events for the given architecture in perfmon jsons (e.g. GenuineIntel-6-BE)")
if(perf_records_dump_perfmon)
  message(STATUS "${PROJECT_NAME} > dumping perfmon info for CPUID Family-Model: ${perf_records_dump_perfmon}")
  set(GENERATED_HEADER "${CMAKE_CURRENT_LIST_DIR}/include/perf_records/events_map_raw_testing.hpp")
  get_filename_component(GENERATED_TARGET "${GENERATED_HEADER}" NAME_WE)
  message(STATUS "${PROJECT_NAME} > got ${GENERATED_TARGET}")

  include(tools/BuildTimeTools.cmake)
  perf_records_setup_dump_perfmon("${GENERATED_TARGET}"
    "${CMAKE_CURRENT_LIST_DIR}/intel_perfmon/"
    "${perf_records_dump_perfmon}"
    "perf_events_raw_testing"
    "${GENERATED_HEADER}"
  )
endif()

# helper targets for the project build
add_library(perf_records_compile_settings INTERFACE)
add_library(perf_records::compile_settings ALIAS perf_records_compile_settings)

if(perf_records_WARNING_FLAGS)
  message(STATUS "${PROJECT_NAME} > setting warning flags: ${perf_records_WARNING_FLAGS}")
  target_compile_options(perf_records_compile_settings INTERFACE ${perf_records_WARNING_FLAGS})
endif()

if(perf_records_NAMESPACE_NAME_DEFINE)
  message(STATUS "${PROJECT_NAME} > setting definitions: ${perf_records_NAMESPACE_NAME_DEFINE}")
  target_compile_definitions(perf_records_compile_settings INTERFACE ${perf_records_NAMESPACE_NAME_DEFINE})
endif()

# main library targets
message(STATUS "${PROJECT_NAME} > in directory ${CMAKE_CURRENT_LIST_DIR} adding include/perf_records")
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/include/perf_records")

set(_perf_records_BUILD_EXAMPLES ${PROJECT_IS_TOP_LEVEL} CACHE BOOL "")
if(_perf_records_BUILD_EXAMPLES)
  message(STATUS "${PROJECT_NAME} > adding examples directory ${CMAKE_CURRENT_LIST_DIR}/examples")
  add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/examples")
endif()