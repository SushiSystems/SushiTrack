# CMakeLists.txt
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Builds sushitrack_infer_core (pure C++17, zero SushiAI/OpenCV) and, when
# SUSHITRACK_BUILD_INFERENCE is ON, the stock sushitrack_infer executable.

add_library(sushitrack_infer_core STATIC
    core/frame_rate_meter.cpp
    core/mot_file_detector.cpp
    core/mot_writers.cpp
    core/plugin_detector.cpp
    core/plugin_extractor.cpp
    core/ppm_sequence_source.cpp
    core/profile_sink.cpp
    core/tracking_pipeline.cpp)
target_include_directories(sushitrack_infer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sushitrack_infer_core PUBLIC tracker_adapters mot_engine_runner)
set_target_properties(sushitrack_infer_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
sushitrack_link_profiling(sushitrack_infer_core)
sushitrack_apply_sanitizers(sushitrack_infer_core)
sushi_precompile_headers(sushitrack_infer_core)

if(SUSHITRACK_BUILD_INFERENCE)
    set(SUSHITRACK_INFER_SOURCES
        main.cpp
        sushiai/sushiai_runtime_handle.cpp
        sushiai/sushiai_detector.cpp)
    if(SUSHITRACK_HAS_OPENCV)
        list(APPEND SUSHITRACK_INFER_SOURCES
            opencv/opencv_video_source.cpp
            opencv/image_sequence_source.cpp
            opencv/opencv_display_sink.cpp
            opencv/opencv_video_writer_sink.cpp
            opencv/track_overlay.cpp)
    endif()

    add_executable(sushitrack_infer ${SUSHITRACK_INFER_SOURCES})
    target_include_directories(sushitrack_infer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(sushitrack_infer PRIVATE
        sushitrack_infer_core
        SushiAI::vision_c)
    if(SUSHITRACK_HAS_OPENCV)
        target_compile_definitions(sushitrack_infer PRIVATE SUSHITRACK_HAS_OPENCV=1)
        target_link_libraries(sushitrack_infer PRIVATE ${SUSHITRACK_OPENCV_LIBS})
    endif()
    sushitrack_apply_sanitizers(sushitrack_infer)
    if(WIN32)
        add_custom_command(TARGET sushitrack_infer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:sushitrack_infer>
                $<TARGET_FILE_DIR:sushitrack_infer>
            COMMAND_EXPAND_LISTS
            COMMENT "Copying runtime DLLs beside sushitrack_infer...")
    endif()
endif()
