set(CTEST_SOURCE_DIRECTORY "${CTEST_SCRIPT_DIRECTORY}")
set(CTEST_BINARY_DIRECTORY "${CTEST_SOURCE_DIRECTORY}/build_coverage")
set(CTEST_CMAKE_GENERATOR "Ninja")

set(CTEST_BUILD_NAME "Coverage")
if(NOT DEFINED CTEST_COVERAGE_COMMAND)
  set(CTEST_COVERAGE_COMMAND "llvm-cov")
endif()
if(NOT DEFINED CTEST_COVERAGE_EXTRA_FLAGS AND CTEST_COVERAGE_COMMAND MATCHES "llvm-cov")
  set(CTEST_COVERAGE_EXTRA_FLAGS "gcov")
endif()
message(STATUS "CTestCoverage.cmake > COVERAGE_COMMAND = ${CTEST_COVERAGE_COMMAND}")
message(STATUS "CTestCoverage.cmake > COVERAGE_EXTRA_FLAGS = ${CTEST_COVERAGE_EXTRA_FLAGS}")

set(CTEST_CONFIGURATION_TYPE Debug)

ctest_start(Continuous)

set(_flags --coverage)
set(_configure_options
    "-DCMAKE_BUILD_TYPE=Debug"
    "-DCMAKE_CXX_COMPILER=clang++"
    "-DCMAKE_CXX_FLAGS=${_flags}"
    "-DPERF_RECORDS_DUMP_PERFMON=GenuineIntel-6-BE"
)
ctest_configure(OPTIONS "${_configure_options}")

ctest_build(PARALLEL_LEVEL 8)

set(ENV{CMAKE_OUTPUT_ON_FAILURE} ON)
ctest_test(
    INCLUDE_LABEL "unit"
    PARALLEL_LEVEL 8
)

# TODO: none of these regexps get rid of the complaints about catch2 files
file(WRITE "${CTEST_BINARY_DIRECTORY}/CTestCustom.cmake" [=[
list(APPEND CTEST_CUSTOM_COVERAGE_EXCLUDE
    ".*/_deps/.*"
    ".*/catch2/.*"
    "src/catch2/.*" # relative paths as llvm-cov reports them
    "/usr/include/.*"
)
]=])
ctest_read_custom_files(${CTEST_BINARY_DIRECTORY})

#ctest_coverage()
# let's just block out whatever is failing there
# it does produce the coverage data for CDash anyway
ctest_coverage(CAPTURE_CMAKE_ERROR _cov_err RETURN_VALUE _cov_rv)
message(STATUS "COVERAGE: cmake_err=[${_cov_err}] return_value=[${_cov_rv}]")
