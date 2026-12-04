set(CTEST_SOURCE_DIRECTORY "${CTEST_SCRIPT_DIRECTORY}")
set(CTEST_BINARY_DIRECTORY "${CTEST_SOURCE_DIRECTORY}/build_coverage")
set(CTEST_CMAKE_GENERATOR "Ninja")

set(CTEST_BUILD_NAME "Coverage")
set(CTEST_COVERAGE_COMMAND "llvm-cov")
set(CTEST_COVERAGE_EXTRA_FLAGS "gcov")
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

file(WRITE "${CTEST_BINARY_DIRECTORY}/CTestCustom.cmake" [=[
list(APPEND CTEST_CUSTOM_COVERAGE_EXCLUDE
    ".*/_deps/.*"
    ".*/catch2/.*"
)
]=])
ctest_read_custom_files(${CTEST_BINARY_DIRECTORY})
ctest_coverage()