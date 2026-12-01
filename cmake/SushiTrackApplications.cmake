# SushiTrackApplications.cmake
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Adds the programs under applications/ to the tree when SUSHITRACK_BUILD_APPLICATIONS is on.

# Adds applications/ as a subdirectory of the tree when SUSHITRACK_BUILD_APPLICATIONS is on.
function(sushitrack_add_applications)
    if(SUSHITRACK_BUILD_APPLICATIONS)
        add_subdirectory("${PROJECT_SOURCE_DIR}/applications")
    endif()
endfunction()
