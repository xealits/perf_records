message(STATUS "${PROJECT_NAME} > adding unit tests in ${CMAKE_CURRENT_LIST_DIR}/")

include(FetchContent)

#find_package(Catch2 3 REQUIRED)
find_package(Catch2 3 QUIET)
if(Catch2_FOUND)
  list(APPEND CMAKE_MODULE_PATH ${Catch2_DIR})

else()
    FetchContent_Declare(
        Catch2
        #GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        #GIT_TAG        v3.8.1
        URL       https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        URL_HASH  SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
        #FIND_PACKAGE_ARGS 3
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras/)
endif()

add_executable(unit_tests basic.cpp)
target_link_libraries(unit_tests
    PRIVATE
    perf_records::perf_counters perf_records::records perf_records::compile_settings
    Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(unit_tests
    TEST_PREFIX "unit."
    PROPERTIES LABELS "unit"
    ADD_TAGS_AS_LABELS # newer feature
)

add_custom_target(run_unit_tests
    COMMAND ${CMAKE_CTEST_COMMAND} -L "unit" --output-on-failure -j 4
    DEPENDS unit_tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    VERBATIM
    USES_TERMINAL
)
