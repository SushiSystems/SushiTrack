# CMakeLists.txt
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Builds the shared library sushitrack and its object twin sushitrack_static, which the tests
# link; docs/architecture/BUILD_SYSTEM.md gives the reasons for the twin.
#
# Pure-internal translation units that never touch SUSHITRACK_API, SUSHITRACK_EXPORTS or
# SUSHITRACK_STATIC (including all Eigen Kalman/IMM filters and association cost calculators)
# compile once into sushitrack_internal (OBJECT with PIC) and are linked directly into both
# sushitrack and test executables, preserving static filter registration without double compiles.

file(GLOB_RECURSE SUSHITRACK_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

set(SUSHITRACK_INTERNAL_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/association/admissible_groups.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/cosine_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/diou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/fuse_score_decorator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/fused_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/gated_iou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/giou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/height_iou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/iou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/lapjv.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/last_observation_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/observation_momentum_decorator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/overlap_calculator_factory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/pure_reid_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/reid_first_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/association/siou_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/detection/object.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/detection/rect.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/filtering/generic_kalman_factory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/filtering/imm_filter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/filtering/kalman_filter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/filtering/nsa_kalman_filter.cpp"
)

set(SUSHITRACK_EXPORT_SOURCES ${SUSHITRACK_SOURCES})
list(REMOVE_ITEM SUSHITRACK_EXPORT_SOURCES ${SUSHITRACK_INTERNAL_SOURCES})

add_library(sushitrack_internal OBJECT ${SUSHITRACK_INTERNAL_SOURCES})
set_target_properties(sushitrack_internal PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(sushitrack_internal PUBLIC
    ${PROJECT_SOURCE_DIR}/include
    ${EIGEN3_INCLUDE_DIR})
target_include_directories(sushitrack_internal PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/third_party)
target_link_libraries(sushitrack_internal PRIVATE SushiLog::SushiLog)
sushitrack_apply_logging(sushitrack_internal PRIVATE)
sushitrack_link_profiling(sushitrack_internal)
sushitrack_apply_sanitizers(sushitrack_internal)
sushi_precompile_headers(sushitrack_internal EXTRA <Eigen/Core> <Eigen/Dense>)

set(_sushitrack_profiler_parts "${CMAKE_CURRENT_SOURCE_DIR}/profiling/sushitrack_profiler_parts.cpp")

add_library(sushitrack SHARED
    ${SUSHITRACK_EXPORT_SOURCES}
    $<TARGET_OBJECTS:sushitrack_internal>)
target_compile_definitions(sushitrack PRIVATE SUSHITRACK_EXPORTS)
target_include_directories(sushitrack PUBLIC
    ${PROJECT_SOURCE_DIR}/include
    ${EIGEN3_INCLUDE_DIR})
target_include_directories(sushitrack PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/third_party)
target_link_libraries(sushitrack PRIVATE SushiLog::SushiLog)
sushitrack_apply_logging(sushitrack PRIVATE)
sushitrack_apply_profiling(sushitrack)
sushitrack_apply_sanitizers(sushitrack)
sushi_precompile_headers(sushitrack
    EXTRA <Eigen/Core> <Eigen/Dense>
    SKIP "${_sushitrack_profiler_parts}")

add_library(sushitrack_static OBJECT EXCLUDE_FROM_ALL ${SUSHITRACK_EXPORT_SOURCES})
target_compile_definitions(sushitrack_static PUBLIC SUSHITRACK_STATIC)
target_include_directories(sushitrack_static PUBLIC
    ${PROJECT_SOURCE_DIR}/include
    ${EIGEN3_INCLUDE_DIR})
target_include_directories(sushitrack_static PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/third_party)
target_link_libraries(sushitrack_static PUBLIC SushiLog::SushiLog)
sushitrack_apply_logging(sushitrack_static PUBLIC)
sushitrack_apply_profiling(sushitrack_static)
sushitrack_apply_sanitizers(sushitrack_static)
sushi_precompile_headers(sushitrack_static
    EXTRA <Eigen/Core> <Eigen/Dense>
    SKIP "${_sushitrack_profiler_parts}")
