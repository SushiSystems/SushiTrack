# CMakeLists.txt
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Builds sushitrack_tests from the mirror of the library and sushitrack_application_tests from
# the mirror of applications/; the size of each suite is its label.

if(SUSHITRACK_BUILD_TESTS)
    find_package(GTest REQUIRED)
    file(GLOB_RECURSE SUSHITRACK_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*/test_*.cpp")
    list(FILTER SUSHITRACK_TEST_SOURCES EXCLUDE REGEX "/applications/")
    set(_sushitrack_tests_unity_skip
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_cosine_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_diou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_fuse_score_decorator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_fused_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_gated_iou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_giou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_height_iou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_iou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_last_observation_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_observation_momentum_decorator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_pure_reid_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_reid_first_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/association/test_siou_cost_calculator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/c_api/test_create_tracker.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/c_api/test_sushitrack_c/test_create_validation.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/c_api/test_sushitrack_c/test_error_handling.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/c_api/test_sushitrack_export.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/filtering/test_kalman_filter.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/filtering/test_nsa_kalman_filter.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/profiling/test_profiling/test_compiled_out.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_frame_timing_policy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_buffers.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_end_to_end.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_full_stack.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_occlusion_recovery.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_profiling.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_tentative_lifecycle.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracker/test_time_aware.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracklet/test_appearance_features.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_tracklet/test_lifecycle.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tracking/test_wall_clock_timing_policy.cpp"
    )
    sushitrack_add_sized_test_program(sushitrack_tests
        TEST_SOURCES ${SUSHITRACK_TEST_SOURCES}
        UNITY_SKIP ${_sushitrack_tests_unity_skip}
        ENVIRONMENT "SUSHITRACK_CONFIG=${PROJECT_SOURCE_DIR}/assets/sushitrack.json")

    # A header with no runtime promise keeps compile_<name>.cpp, whose static_asserts are its
    # test: the build of this object library is the check.
    file(GLOB_RECURSE SUSHITRACK_COMPILE_CHECKS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*/compile_*.cpp")
    list(FILTER SUSHITRACK_COMPILE_CHECKS EXCLUDE REGEX "/applications/")
    if(SUSHITRACK_COMPILE_CHECKS)
        add_library(sushitrack_compile_checks OBJECT ${SUSHITRACK_COMPILE_CHECKS})
        target_compile_features(sushitrack_compile_checks PRIVATE cxx_std_17)
        target_link_libraries(sushitrack_compile_checks PRIVATE sushitrack_static)
    endif()

    if(SUSHITRACK_BUILD_APPLICATIONS)
        file(GLOB_RECURSE SUSHITRACK_APPLICATION_TEST_SOURCES CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/*/test_*.cpp")
        set(_sushitrack_app_tests_unity_skip
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/benchmarks/mot_engine/test_mot_sequence.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/tracker_bridge/test_json_settings.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/tracker_bridge/test_tracker_adapter.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/tracker_bridge/test_tracker_bridge.cpp"
        )
        sushitrack_add_sized_test_program(sushitrack_application_tests
            TEST_SOURCES ${SUSHITRACK_APPLICATION_TEST_SOURCES}
            LINK mot_engine_runner tracker_bridge sushitrack_infer_core
            UNITY_SKIP ${_sushitrack_app_tests_unity_skip}
            ENVIRONMENT "SUSHITRACK_CONFIG=${PROJECT_SOURCE_DIR}/assets/sushitrack.json")

        # A header with no runtime promise keeps compile_<name>.cpp, whose static_asserts are
        # its test: the build of this object library is the check.
        file(GLOB_RECURSE SUSHITRACK_APPLICATION_COMPILE_CHECKS CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/applications/*/compile_*.cpp")
        list(FILTER SUSHITRACK_APPLICATION_COMPILE_CHECKS EXCLUDE REGEX
            "/applications/inference/(opencv|sushiai)/")
        if(SUSHITRACK_APPLICATION_COMPILE_CHECKS)
            add_library(sushitrack_application_compile_checks OBJECT
                ${SUSHITRACK_APPLICATION_COMPILE_CHECKS})
            target_compile_features(sushitrack_application_compile_checks PRIVATE cxx_std_17)
            target_link_libraries(sushitrack_application_compile_checks PRIVATE
                mot_engine_runner tracker_bridge sushitrack_infer_core)
        endif()

        if(SUSHITRACK_BUILD_INFERENCE)
            file(GLOB_RECURSE SUSHITRACK_INFERENCE_COMPILE_CHECKS CONFIGURE_DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/applications/inference/sushiai/compile_*.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/applications/inference/opencv/compile_*.cpp")
            if(SUSHITRACK_INFERENCE_COMPILE_CHECKS)
                add_library(sushitrack_inference_compile_checks OBJECT
                    ${SUSHITRACK_INFERENCE_COMPILE_CHECKS})
                target_compile_features(sushitrack_inference_compile_checks PRIVATE cxx_std_17)
                target_link_libraries(sushitrack_inference_compile_checks PRIVATE
                    sushitrack_infer_core SushiAI::vision_c)
            endif()
        endif()
    endif()
endif()
