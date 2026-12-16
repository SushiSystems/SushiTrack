/**************************************************************************/
/* frame_sink.hpp                                                         */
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
 * @file frame_sink.hpp
 * @brief Declares FrameResult and the FrameSink interface.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

#include <mot_detection.hpp>
#include <track_result.hpp>
#include <core/frame_view.hpp>

namespace SushiTrack::Inference
{
    /** @brief Bundles one processed frame's pixels, detections, tracks and elapsed step time. */
    struct FrameResult
    {
        int frame_id = 0;                                             /**< 1-based frame index. */
        FrameView frame{};                                            /**< Non-owning frame view. */
        const std::vector<TrackerBridge::MOTDetection>* detections = nullptr; /**< Frame dets. */
        const std::vector<TrackerBridge::TrackResult>* tracks = nullptr;      /**< Frame tracks. */
        float dt = 0.0f;                                              /**< Frame step in seconds. */
        double frames_per_second = 0.0;                               /**< Measured throughput. */
    };

    /** @brief Consumes per-frame tracking outputs (display, video writer, MOT logs, profiling). */
    class FrameSink
    {
        public:
            /** @brief Releases sink resources. */
            virtual ~FrameSink() = default;

            /** @brief Called right before detection, ReID and tracking start for a frame. */
            virtual void on_frame_begin(int /*frame_id*/)
            {

            }

            /** @brief Handles one frame; returning false requests a clean pipeline stop. */
            [[nodiscard]] virtual bool on_frame(const FrameResult& result) = 0;

            /** @brief Flushes and finalises outputs after the frame loop exits. */
            virtual void finish() = 0;
    };

} // namespace SushiTrack::Inference
