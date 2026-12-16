/**************************************************************************/
/* tracking_pipeline.hpp                                                  */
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
 * @file tracking_pipeline.hpp
 * @brief Declares TrackingPipeline, orchestrating source, detector, ReID, tracker and sinks.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include <tracker_adapter.hpp>
#include <core/detector.hpp>
#include <core/feature_extractor.hpp>
#include <core/frame_sink.hpp>
#include <core/frame_source.hpp>

namespace SushiTrack::Inference
{
    /** @brief Summary metrics reported after TrackingPipeline::run() completes. */
    struct PipelineStats
    {
        std::size_t frames_processed = 0;  /**< Frames processed through detect + track. */
        double total_seconds = 0.0;        /**< Wall-clock duration of the loop in seconds. */
        std::size_t total_detections = 0;  /**< Cumulative detections emitted. */
        std::size_t total_tracks = 0;      /**< Cumulative confirmed tracks emitted. */

        /** @brief Returns mean throughput in frames per second, or 0 when no time elapsed. */
        [[nodiscard]] double average_fps() const noexcept
        {
            return total_seconds > 0.0
                       ? static_cast<double>(frames_processed) / total_seconds
                       : 0.0;
        }
    };

    /**
     * @brief Orchestrates frame reading, detection, feature extraction, tracking and output sinks
     *        purely through their interfaces.
     */
    class TrackingPipeline final
    {
        public:
            /**
             * @brief Constructs the pipeline over caller-owned or moved stage implementations.
             * @param wall_clock_dt When true (live camera), measures real elapsed dt per frame;
             *        when false, uses fixed `1.0f / source.fps()`.
             */
            TrackingPipeline(FrameSource& source, Detector& detector, FeatureExtractor& extractor,
                             TrackerBridge::TrackerAdapter& tracker,
                             std::vector<std::unique_ptr<FrameSink>> sinks,
                             bool wall_clock_dt = false);

            /**
             * @brief Sets tracker frame rate once, runs every frame (including empty detection
             *        frames), stops if any sink returns false, and calls finish() on every sink.
             */
            [[nodiscard]] PipelineStats run();

        private:
            FrameSource& source_;                         /**< Produces decoded frames. */
            Detector& detector_;                          /**< Produces per-frame detections. */
            FeatureExtractor& extractor_;                 /**< Extracts ReID embeddings. */
            TrackerBridge::TrackerAdapter& tracker_;      /**< Associates detections into tracks. */
            std::vector<std::unique_ptr<FrameSink>> sinks_; /**< Ordered output sinks. */
            bool wall_clock_dt_ = false;                  /**< Fixed fps dt vs live wall clock. */
    };

} // namespace SushiTrack::Inference
