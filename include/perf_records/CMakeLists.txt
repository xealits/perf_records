message(STATUS "${PROJECT_NAME} > adding targets in directory ${CMAKE_CURRENT_LIST_DIR}")

foreach(hdr perf_counters records counters events_map linux_sys_perf_events)
  set(target_name perf_records_${hdr}) # internal hard-to-collide name
  add_library(${target_name} INTERFACE "${CMAKE_CURRENT_LIST_DIR}/${hdr}.hpp")
  set_target_properties(${target_name} PROPERTIES EXPORT_NAME ${hdr})
  target_include_directories(${target_name} INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/../>"
    "$<INSTALL_INTERFACE:include>"
  )
  add_library(perf_records::${hdr} ALIAS ${target_name})
  
  # link the include all
  list(APPEND _all_libs ${target_name})
endforeach()

add_executable(perf_records_include_all include_all.cpp)
target_link_libraries(perf_records_include_all PRIVATE ${_all_libs})
add_test(NAME include_all COMMAND perf_records_include_all)
set_tests_properties(include_all PROPERTIES LABELS unit)