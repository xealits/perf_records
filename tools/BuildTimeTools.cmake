message(STATUS "${PROJECT_NAME} > setting up external projects in BuildTimeTools")

include(ExternalProject)

# the build tools are kept in an isolated Release cache
set(TOOLS_BUILD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.build-tools/")
set(TOOL_CACHE_DIR "${TOOLS_BUILD_DIR}/dump_perfmon")
set(TOOL_BIN_DIR    "${TOOL_CACHE_DIR}/bin")
set(GEN_PMU_EXE     "${TOOL_BIN_DIR}/dump_perfmon${CMAKE_EXECUTABLE_SUFFIX}")

# for newer CMakes
if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()

ExternalProject_Add(pmu_tool_proj
    PREFIX     "${TOOL_CACHE_DIR}"
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/dump_perfmon"
    BINARY_DIR "${TOOL_CACHE_DIR}/build"
    STAMP_DIR  "${TOOL_CACHE_DIR}/stamp"
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=Debug
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        -Dgen_pmu_tool_WRITE_CLANGD_COMPILATION_DATABASE=ON
        -DCMAKE_RUNTIME_OUTPUT_DIRECTORY=${TOOL_BIN_DIR}
        #-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE=${TOOL_BIN_DIR}
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --config Release
    INSTALL_COMMAND ""
    BUILD_ALWAYS TRUE
    BUILD_BYPRODUCTS "${GEN_PMU_EXE}"
)

# gitignore all build-tools
if(PROJECT_IS_TOP_LEVEL)
  file(WRITE "${TOOLS_BUILD_DIR}/.gitignore" "*")
endif()

#function(perf_records_setup_dump_perfmon GEN_TARGET PATH_TO_PERFMON_DIR PERFMON_FAMILY_MODEL MAP_NAME GENERATE_HEADER_PATH)
function(perf_records_setup_dump_perfmon PATH_TO_PERFMON_DIR PERFMON_FAMILY_MODEL GENERATE_HEADER_PATH MAP_NAME PERFMON_TARGET_OUT)
    message(STATUS "${PROJECT_NAME} > BuildTimeTools perf_records_setup_dump_perfmon for ${PERFMON_FAMILY_MODEL} in ${GENERATE_HEADER_PATH}")

    add_custom_command(
        OUTPUT "${GENERATE_HEADER_PATH}" # to trigger the command a target must include the header in its sources
        COMMAND "${GEN_PMU_EXE}" "${PATH_TO_PERFMON_DIR}" "${PERFMON_FAMILY_MODEL}" "${MAP_NAME}" "${GENERATE_HEADER_PATH}"
        DEPENDS pmu_tool_proj "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/dump_perfmon/dump_perfmon.cpp" "${PATH_TO_PERFMON_DIR}/mapfile.csv" # TODO: hardcoding the internals: mapfile.csv
        COMMENT "Generating ${GENERATE_HEADER_PATH} from ${PATH_TO_PERFMON_DIR}"
        VERBATIM
    )

    # same type INTERFACE target as all the headers include/perf_records
    get_filename_component(GENERATED_TARGET_NAME "${GENERATED_HEADER}" NAME_WE)
    set(target_name perf_records_${GENERATED_TARGET_NAME})

    add_library(${target_name} INTERFACE "${GENERATE_HEADER_PATH}")
    set_target_properties(${target_name} PROPERTIES EXPORT_NAME ${GENERATED_TARGET_NAME})
    target_include_directories(${target_name} INTERFACE
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/../>"
        "$<INSTALL_INTERFACE:include>"
    )
    set(target_alias "perf_records::${GENERATED_TARGET_NAME}")
    add_library(perf_records::${GENERATED_TARGET_NAME} ALIAS ${target_name})

    set(${PERFMON_TARGET_OUT} "${target_alias}" PARENT_SCOPE)
    message(STATUS "${PROJECT_NAME} > BuildTimeTools perf_records_setup_dump_perfmon added ${target_name} as ${target_alias} in ${PERFMON_TARGET_OUT}")
endfunction()
