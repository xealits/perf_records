set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "")

if(NOT DEFINED perf_records_IDE_HELPERS)
  message(STATUS "${PROJECT_NAME} > setting perf_records_IDE_HELPERS to defaults")
endif()
set(perf_records_IDE_HELPERS "GIT_IGNORE_BUILDS=ON;WRITE_CLANGD_CONFIG=ON" CACHE STRING "")

if(perf_records_IDE_HELPERS)
  include(${CMAKE_CURRENT_LIST_DIR}/IdeHelpers.cmake)
  _perf_records_apply_ide_helpers(perf_records_IDE_HELPERS)
endif()