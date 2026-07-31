cmake_minimum_required(VERSION 3.20)
project(KissingDuck VERSION 0.1.0 LANGUAGES C CXX)

include(CTest)

if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8)
endif()

add_library(kissingduck_dsp STATIC
  src/dsp/Envelope.cpp
  src/dsp/Envelope.h
  src/dsp/EnvelopePresets.cpp
  src/dsp/EnvelopePresets.h
  src/dsp/TriggerDetector.cpp
  src/dsp/TriggerDetector.h
  src/dsp/Timing.cpp
  src/dsp/Timing.h
)
target_include_directories(kissingduck_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(kissingduck_dsp PUBLIC cxx_std_17)

if(BUILD_TESTING)
  add_executable(kissingduck_dsp_tests tests/EnvelopeTests.cpp)
  target_link_libraries(kissingduck_dsp_tests PRIVATE kissingduck_dsp)
  add_test(NAME kissingduck.dsp.envelope COMMAND kissingduck_dsp_tests)

  add_executable(kissingduck_trigger_tests tests/TriggerDetectorTests.cpp)
  target_link_libraries(kissingduck_trigger_tests PRIVATE kissingduck_dsp)
  add_test(NAME kissingduck.dsp.trigger COMMAND kissingduck_trigger_tests)

  add_executable(kissingduck_scope_tests tests/ScopeBufferTests.cpp)
  target_include_directories(kissingduck_scope_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_compile_features(kissingduck_scope_tests PRIVATE cxx_std_17)
  add_test(NAME kissingduck.visualization.scope COMMAND kissingduck_scope_tests)

  add_executable(kissingduck_timing_tests tests/TimingTests.cpp)
  target_link_libraries(kissingduck_timing_tests PRIVATE kissingduck_dsp)
  add_test(NAME kissingduck.dsp.timing COMMAND kissingduck_timing_tests)

  add_executable(kissingduck_integration_tests tests/DuckingIntegrationTests.cpp)
  target_link_libraries(kissingduck_integration_tests PRIVATE kissingduck_dsp)
  add_test(NAME kissingduck.dsp.integration COMMAND kissingduck_integration_tests)
endif()

set(IPLUG2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/iPlug2" CACHE PATH "iPlug2 root")

if(NOT EXISTS "${IPLUG2_DIR}/iPlug2.cmake")
  message(FATAL_ERROR "iPlug2 is missing. Run: git submodule update --init --recursive")
endif()

include("${IPLUG2_DIR}/iPlug2.cmake")
find_package(iPlug2 REQUIRED)

iplug_add_plugin(${PROJECT_NAME}
  SOURCES
    src/KissingDuck.cpp
    src/KissingDuck.h
    src/diagnostics/UserLog.cpp
    src/diagnostics/UserLog.h
    src/ui/EnvelopeControl.cpp
    src/ui/EnvelopeControl.h
    src/ui/EnvelopePresetControl.cpp
    src/ui/EnvelopePresetControl.h
    src/visualization/ScopeBuffer.h
    resources/font.rc
    resources/resource.h
  FORMATS APP VST3
  LINK kissingduck_dsp
)
