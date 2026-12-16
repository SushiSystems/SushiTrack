# SushiTrackOpenCV.cmake
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Finds optional OpenCV (video I/O, JPEG/PNG sequence reading and display) when
# SUSHITRACK_BUILD_INFERENCE is ON. Without OpenCV, sushitrack_infer still builds and runs
# binary PPM image sequences, SushiAI::vision_c, MOT files and plugins.

set(SUSHITRACK_HAS_OPENCV OFF)
set(SUSHITRACK_OPENCV_LIBS "")

if(SUSHITRACK_BUILD_INFERENCE)
    # Upstream OpenCVConfig.cmake only recognises MSVC or MinGW on Windows; Clang targeting the
    # MSVC ABI leaves OpenCV_ARCH and OpenCV_RUNTIME unset unless supplied before find_package().
    if(WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND NOT MINGW)
        if(NOT DEFINED OpenCV_ARCH OR "${OpenCV_ARCH}" STREQUAL "")
            if(CMAKE_SIZEOF_VOID_P EQUAL 8)
                set(OpenCV_ARCH "x64")
            else()
                set(OpenCV_ARCH "x86")
            endif()
        endif()
        if(NOT DEFINED OpenCV_RUNTIME OR "${OpenCV_RUNTIME}" STREQUAL "")
            if(DEFINED CMAKE_CXX_SIMULATE_VERSION AND CMAKE_CXX_SIMULATE_VERSION VERSION_LESS "19.30")
                set(OpenCV_RUNTIME "vc16")
            else()
                set(OpenCV_RUNTIME "vc17")
            endif()
        endif()
    endif()

    find_package(OpenCV QUIET COMPONENTS core imgproc imgcodecs videoio highgui)
    if(OpenCV_FOUND)
        set(SUSHITRACK_HAS_OPENCV ON)
        set(SUSHITRACK_OPENCV_LIBS ${OpenCV_LIBS})
        message(STATUS "Found OpenCV ${OpenCV_VERSION}: ${OpenCV_DIR}")
    elseif(DEFINED OpenCV_DIR AND NOT "${OpenCV_DIR}" STREQUAL "" AND NOT "${OpenCV_DIR}" STREQUAL "OpenCV_DIR-NOTFOUND")
        message(WARNING
            "OpenCV_DIR was set (${OpenCV_DIR}) but OpenCV could not be configured "
            "(arch=${OpenCV_ARCH}, runtime=${OpenCV_RUNTIME}); building sushitrack_infer "
            "without video/display I/O")
    else()
        message(STATUS
            "OpenCV not found; building sushitrack_infer without video/display I/O "
            "(PPM sequences + SushiAI enabled; install opencv4 via `st setup` or conda-forge libopencv)")
    endif()
endif()
