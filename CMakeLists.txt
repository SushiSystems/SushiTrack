# CMakeLists.txt
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

cmake_minimum_required(VERSION 3.29)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SushiTrackSushiCore)
sushitrack_find_sushicore_modules()
include(SushiBuild)
sushi_vcpkg_disable_applocal()
sushi_toolchain_bootstrap()

project(sushitrack VERSION 0.2.0 LANGUAGES CXX C)

sushi_build_policy()
sushi_pin_abi()

include(SushiTrackBuildPolicy)
include(SushiTrackSanitizers)
include(SushiTrackEigen)
include(SushiTrackSushiLog)
include(SushiTrackSushiProfiler)
include(SushiTrackTests)
include(SushiTrackApplications)

option(SUSHITRACK_BUILD_TESTS "Build sushitrack_tests from the mirror under tests/" ON)
option(SUSHITRACK_BUILD_APPLICATIONS "Build tracker_bridge and the mot_engine benchmark" ON)
option(SUSHITRACK_BUILD_INFERENCE "Build sushitrack_infer on SushiAI::vision_c and OpenCV" OFF)

include(SushiTrackSushiAI)
include(SushiTrackOpenCV)

add_subdirectory(source)
sushitrack_add_applications()

enable_testing()
add_subdirectory(tests)
sushi_vcpkg_deploy_runtime()
