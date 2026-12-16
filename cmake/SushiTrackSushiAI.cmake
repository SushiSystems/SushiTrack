# SushiTrackSushiAI.cmake
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Finds the pure-C ABI component SushiAI::vision_c when SUSHITRACK_BUILD_INFERENCE is ON.
# Leaves SYCL, SushiBLAS and SushiRuntime completely off SushiTrack's compile and link lines.

if(SUSHITRACK_BUILD_INFERENCE)
    find_package(SushiAI CONFIG REQUIRED COMPONENTS vision_c)
    message(STATUS "Found SushiAI vision_c ${SushiAI_VERSION}: ${SushiAI_DIR}")
endif()
