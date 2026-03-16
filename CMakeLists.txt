cmake_minimum_required(VERSION 3.20)
project(wildfire_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WF_ENABLE_OPENMP "Enable OpenMP if available" OFF)
option(WF_BUILD_TESTS "Build the repo-owned test suite" ON)
option(WF_BUILD_TOOLS "Build benchmark and validation tools" ON)
option(WF_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

if (WF_ENABLE_OPENMP)
  find_package(OpenMP)
endif()

function(wf_apply_default_compile_options target_name)
  if (MSVC)
    target_compile_options(${target_name} PRIVATE
      /W4
      /EHsc
      /permissive-
      /utf-8
      /Zc:__cplusplus
      /Zc:preprocessor
      /fp:precise)
    if (WF_WARNINGS_AS_ERRORS)
      target_compile_options(${target_name} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    if (WF_WARNINGS_AS_ERRORS)
      target_compile_options(${target_name} PRIVATE -Werror)
    endif()
  endif()
endfunction()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

foreach(config_name Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER "${config_name}" config_upper)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/bin/${config_name}")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
endforeach()

add_library(wildfire_sim
  src/bridge.cpp
  src/engine.cpp
  src/fuel.cpp
  src/geometry.cpp
  src/ingest.cpp
  src/net.cpp
  src/protocol.cpp
  src/scenario_prep.cpp
  src/validation.cpp
  src/weather.cpp
)

target_include_directories(wildfire_sim PUBLIC include)

if (OpenMP_CXX_FOUND)
  target_link_libraries(wildfire_sim PUBLIC OpenMP::OpenMP_CXX)
  target_compile_definitions(wildfire_sim PUBLIC WF_HAS_OPENMP=1)
endif()

if (WIN32)
  target_link_libraries(wildfire_sim PUBLIC ws2_32)
endif()

wf_apply_default_compile_options(wildfire_sim)

if (WF_BUILD_TESTS OR WF_BUILD_TOOLS)
  add_library(wildfire_phase0_support STATIC
    tests/support/wf_fixture_builders.cpp
    tools/wf_benchmark_scenarios.cpp
  )
  target_include_directories(wildfire_phase0_support PUBLIC include tests/support tools)
  target_link_libraries(wildfire_phase0_support PUBLIC wildfire_sim)
  wf_apply_default_compile_options(wildfire_phase0_support)
endif()

add_executable(wildfire_demo examples/demo_main.cpp)
target_link_libraries(wildfire_demo PRIVATE wildfire_sim)
wf_apply_default_compile_options(wildfire_demo)

if (WF_BUILD_TOOLS)
  add_executable(wildfire_benchmark tools/wf_benchmark_main.cpp)
  target_include_directories(wildfire_benchmark PRIVATE tools tests/support)
  target_link_libraries(wildfire_benchmark PRIVATE wildfire_phase0_support wildfire_sim)
  wf_apply_default_compile_options(wildfire_benchmark)

  add_executable(wildfire_ingest_smoke tools/wf_ingest_smoke_main.cpp)
  target_link_libraries(wildfire_ingest_smoke PRIVATE wildfire_sim)
  target_compile_definitions(wildfire_ingest_smoke PRIVATE WF_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  wf_apply_default_compile_options(wildfire_ingest_smoke)

  add_executable(wildfire_prepare_landscape tools/wf_prepare_landscape_main.cpp)
  target_link_libraries(wildfire_prepare_landscape PRIVATE wildfire_sim)
  wf_apply_default_compile_options(wildfire_prepare_landscape)

  add_executable(wildfire_bridge tools/wf_bridge_main.cpp)
  target_include_directories(wildfire_bridge PRIVATE tools tests/support)
  target_link_libraries(wildfire_bridge PRIVATE wildfire_phase0_support wildfire_sim)
  wf_apply_default_compile_options(wildfire_bridge)

  add_executable(wildfire_protocol_client tools/wf_protocol_client_main.cpp)
  target_link_libraries(wildfire_protocol_client PRIVATE wildfire_sim)
  wf_apply_default_compile_options(wildfire_protocol_client)
endif()

if (WF_BUILD_TESTS)
  include(CTest)
  if (BUILD_TESTING)
    add_executable(wildfire_tests
      tests/test_engine_active_tiles.cpp
      tests/test_engine_front_work.cpp
      tests/test_engine_overlays.cpp
      tests/test_engine_spotting.cpp
      tests/test_engine_terrain.cpp
      tests/test_engine_smoke.cpp
      tests/test_fuel_catalog.cpp
      tests/test_geometry.cpp
      tests/test_ingest.cpp
      tests/test_main.cpp
      tests/test_protocol.cpp
      tests/test_scenario_prep.cpp
      tests/test_validation.cpp
      tests/test_weather.cpp
    )
    target_include_directories(wildfire_tests PRIVATE tests tools tests/support)
    target_link_libraries(wildfire_tests PRIVATE wildfire_phase0_support wildfire_sim)
    target_compile_definitions(wildfire_tests PRIVATE WF_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    wf_apply_default_compile_options(wildfire_tests)

    add_test(NAME wildfire_tests COMMAND wildfire_tests)
  endif()
endif()



