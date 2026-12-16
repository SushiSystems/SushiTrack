# CMakeLists.txt
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Builds tracker_adapters, the plugin loader, and tracker_bridge, their C library.

add_subdirectory(${PROJECT_SOURCE_DIR}/third_party/bytetrack ${PROJECT_BINARY_DIR}/bytetrack)
add_subdirectory(${PROJECT_SOURCE_DIR}/third_party/ocsort ${PROJECT_BINARY_DIR}/ocsort)
# Both static libraries end up inside the shared tracker_bridge, which needs PIC on Linux.
set_target_properties(bytetrack libocsort PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(WIN32)
    set(TRACKER_BRIDGE_SHARED_LIB_SRC shared_library_windows.cpp)
else()
    set(TRACKER_BRIDGE_SHARED_LIB_SRC shared_library_linux.cpp)
endif()

add_library(tracker_plugin_loader STATIC
    ${TRACKER_BRIDGE_SHARED_LIB_SRC}
    plugin_tracker_adapter.cpp)
target_include_directories(tracker_plugin_loader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tracker_plugin_loader PUBLIC sushitrack SushiLog::SushiLog)
if(NOT WIN32)
    target_link_libraries(tracker_plugin_loader PRIVATE ${CMAKE_DL_LIBS})
endif()
set_target_properties(tracker_plugin_loader PROPERTIES POSITION_INDEPENDENT_CODE ON)
sushitrack_apply_sanitizers(tracker_plugin_loader)

add_library(tracker_adapters INTERFACE)
target_include_directories(tracker_adapters INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/third_party
    ${PROJECT_SOURCE_DIR}/third_party/bytetrack/include
    ${PROJECT_SOURCE_DIR}/third_party/ocsort/include)
target_link_libraries(tracker_adapters INTERFACE
    sushitrack SushiLog::SushiLog bytetrack libocsort tracker_plugin_loader)

add_library(tracker_bridge SHARED tracker_bridge.cpp)
target_link_libraries(tracker_bridge PRIVATE tracker_adapters)
sushitrack_apply_sanitizers(tracker_bridge)
