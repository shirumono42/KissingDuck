cmake_minimum_required(VERSION 3.20)
project(SideContour VERSION 0.1.0 LANGUAGES C CXX)

set(IPLUG2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/iPlug2" CACHE PATH "iPlug2 root")

if(NOT EXISTS "${IPLUG2_DIR}/iPlug2.cmake")
  message(FATAL_ERROR "iPlug2 is missing. Run: git submodule update --init --recursive")
endif()

include("${IPLUG2_DIR}/iPlug2.cmake")
find_package(iPlug2 REQUIRED)

iplug_add_plugin(${PROJECT_NAME}
  SOURCES
    src/SideContour.cpp
    src/SideContour.h
    resources/font.rc
    resources/resource.h
  FORMATS APP VST3
)
