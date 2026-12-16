/**************************************************************************/
/* tracker_bridge.h                                                       */
/**************************************************************************/
/*                          This file is part of:                         */
/*                               SushiTrack                               */
/*               https://github.com/SushiSystems/SushiTrack               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file tracker_bridge.h
 * @brief Declares the C entry points of tracker_bridge, which the Python inference pipeline loads.
 * @author Mustafa Garip
 */

#pragma once

#if defined(_WIN32)
#define TRACKER_BRIDGE_API __declspec(dllexport)
#elif defined(__GNUC__) && __GNUC__ >= 4
#define TRACKER_BRIDGE_API __attribute__((visibility("default")))
#else
#define TRACKER_BRIDGE_API
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    /** @brief Holds one detection handed in from C. */
    typedef struct
    {
            float x;           /**< Left edge. */
            float y;           /**< Top edge. */
            float w;           /**< Width. */
            float h;           /**< Height. */
            float score;       /**< Detection confidence. */
            int label;         /**< Class label. */
            const float* feat; /**< Appearance embedding, or NULL. */
            int feat_dim;      /**< Length of feat. */
    } CDetection;

    /** @brief Tells how tracker_process_c ended. */
    typedef enum
    {
        TRACKER_BRIDGE_OK = 0,               /**< The frame ran and every track was written. */
        TRACKER_BRIDGE_INVALID_ARGUMENT = 1, /**< A pointer was null or a count negative. */
        TRACKER_BRIDGE_TRUNCATED = 2,        /**< Tracks past max_results were left out. */
        TRACKER_BRIDGE_ERROR = 3             /**< The tracker threw; no track was written. */
    } tracker_bridge_status_t;

    /** @brief Holds one track handed back to C. */
    typedef struct
    {
            int track_id; /**< Track identity. */
            float x;      /**< Left edge. */
            float y;      /**< Top edge. */
            float w;      /**< Width. */
            float h;      /**< Height. */
            float score;  /**< Track confidence. */
    } CTrackResult;

    /**
     * @brief Returns a new tracker of the registered @p name, in any case, or NULL.
     */
    TRACKER_BRIDGE_API void* create_tracker(const char* name);

    /**
     * @brief Releases a tracker create_tracker returned; NULL is ignored.
     */
    TRACKER_BRIDGE_API void delete_tracker(void* tracker);

    /**
     * @brief Adapts timing-dependent parameters of @p tracker to @p fps frames per second.
     * @return TRACKER_BRIDGE_OK, TRACKER_BRIDGE_INVALID_ARGUMENT or TRACKER_BRIDGE_ERROR.
     */
    TRACKER_BRIDGE_API tracker_bridge_status_t tracker_set_frame_rate_c(void* tracker, int fps);

    /**
     * @brief Runs one frame with time delta @p dt seconds and writes at most @p max_results tracks.
     * @param dt Positive finite seconds since the previous frame.
     * @param num_results Receives the number of tracks written.
     * @return TRACKER_BRIDGE_OK, TRACKER_BRIDGE_TRUNCATED, TRACKER_BRIDGE_INVALID_ARGUMENT or
     *         TRACKER_BRIDGE_ERROR; each refusal and error is logged under `tracker_bridge`.
     */
    TRACKER_BRIDGE_API tracker_bridge_status_t tracker_process_dt_c(
        void* tracker, const CDetection* detections, int num_detections, float dt,
        CTrackResult* results, int* num_results, int max_results);

    /**
     * @brief Runs one frame with dt = 1.0 and writes at most @p max_results tracks.
     * @param num_results Receives the number of tracks written. It is left alone when @p tracker,
     *        @p results or @p num_results is null, and 0 for any other refusal or error.
     * @return TRACKER_BRIDGE_OK, TRACKER_BRIDGE_TRUNCATED, TRACKER_BRIDGE_INVALID_ARGUMENT or
     *         TRACKER_BRIDGE_ERROR; each refusal and error is logged under `tracker_bridge`.
     */
    TRACKER_BRIDGE_API tracker_bridge_status_t tracker_process_c(
        void* tracker, const CDetection* detections, int num_detections, CTrackResult* results,
        int* num_results, int max_results);

#ifdef __cplusplus
}
#endif
