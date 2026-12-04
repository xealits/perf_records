if(NOT DEFINED SRC_DIR)
  set(SRC_DIR "${CTEST_SCRIPT_DIRECTORY}")
endif()

set(CTEST_SOURCE_DIRECTORY "${SRC_DIR}")
set(CTEST_BINARY_DIRECTORY "${CTEST_SOURCE_DIRECTORY}/script_ctest_build")

set(CTEST_SITE "local")
set(CTEST_BUILD_NAME "local-build")

set(CTEST_CMAKE_GENERATOR "Ninja")

ctest_empty_binary_directory(${CTEST_BINARY_DIRECTORY})
ctest_start("Workflow Test")

ctest_configure(OPTIONS "-DCMAKE_CXX_COMPILER=clang++")

ctest_build(TARGET "example")

ctest_test(
  BUILD "${CTEST_BINARY_DIRECTORY}/"
  PARALLEL_LEVEL 6
  INCLUDE "^workflow_session_example$"
)