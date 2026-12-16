/**************************************************************************/
/* tracking_pipeline.cpp                                                  */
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
 * @file tracking_pipeline.cpp
 * @brief Implements TrackingPipeline.
 * @author Mustafa Garip
 */

#include <core/tracking_pipeline.hpp>

#include <algorithm>
#include <chrono>
#include <utility>

#include <SushiTrack/profiling/profiling.hpp>

#include <core/frame_rate_meter.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Minimum positive frame step in seconds to keep Kalman filters well-conditioned. */
        constexpr float K_MIN_DT_SECONDS = 1e-4f;

        /** @brief The group of the zones around the pipeline's stages. */
        constexpr const char* K_GROUP_INFER = "Infer";
        /** @brief Decoding the next frame from the source. */
        constexpr const char* K_ZONE_READ = "infer.read";
        /** @brief Running the detector and the feature extractor. */
        constexpr const char* K_ZONE_DETECT = "infer.detect";
        /** @brief Updating the tracker. */
        constexpr const char* K_ZONE_TRACK = "infer.track";
        /** @brief Handing the frame to every sink: drawing, display and writers. */
        constexpr const char* K_ZONE_OUTPUT = "infer.output";

        /** @brief Reads the next frame of @p source into @p frame; false when there is none. */
        bool read_frame(FrameSource& source, Frame& frame)
        {
            SUSHITRACK_ZONE(K_ZONE_READ, K_GROUP_INFER);
            return source.next(frame);
        }
    } // namespace

    TrackingPipeline::TrackingPipeline(FrameSource& source, Detector& detector,
                                       FeatureExtractor& extractor,
                                       TrackerBridge::TrackerAdapter& tracker,
                                       std::vector<std::unique_ptr<FrameSink>> sinks,
                                       bool wall_clock_dt)
        : source_(source),
          detector_(detector),
          extractor_(extractor),
          tracker_(tracker),
          sinks_(std::move(sinks)),
          wall_clock_dt_(wall_clock_dt)
    {

    }

    PipelineStats TrackingPipeline::run()
    {
        const int fps = std::max(1, source_.fps());
        const float fixed_dt = 1.0f / static_cast<float>(fps);
        tracker_.set_frame_rate(fps);

        PipelineStats stats;
        FrameRateMeter meter;
        Frame frame;
        std::vector<TrackerBridge::MOTDetection> detections;
        using Clock = std::chrono::steady_clock;

        const auto loop_start = Clock::now();
        auto last_tick = loop_start;
        bool has_previous = false;

        while (read_frame(source_, frame))
        {
            const auto now = Clock::now();
            float dt = fixed_dt;
            if (wall_clock_dt_ && has_previous)
            {
                const float elapsed = std::chrono::duration<float>(now - last_tick).count();
                dt = std::max(elapsed, K_MIN_DT_SECONDS);
            }
            last_tick = now;
            has_previous = true;

            for (const std::unique_ptr<FrameSink>& sink : sinks_)
                sink->on_frame_begin(frame.frame_id);

            const FrameView view = frame.view();
            {
                SUSHITRACK_ZONE(K_ZONE_DETECT, K_GROUP_INFER);
                detector_.detect(frame.frame_id, view, detections);
                extractor_.extract(view, detections);
            }
            std::vector<TrackerBridge::TrackResult> tracks;
            {
                SUSHITRACK_ZONE(K_ZONE_TRACK, K_GROUP_INFER);
                tracks = tracker_.update(detections, dt);
            }

            ++stats.frames_processed;
            stats.total_detections += detections.size();
            stats.total_tracks += tracks.size();

            const FrameResult result{frame.frame_id, view, &detections, &tracks, dt,
                                     meter.record(Clock::now())};
            bool keep_running = true;
            {
                SUSHITRACK_ZONE(K_ZONE_OUTPUT, K_GROUP_INFER);
                for (const std::unique_ptr<FrameSink>& sink : sinks_)
                {
                    if (!sink->on_frame(result))
                        keep_running = false;
                }
            }
            if (!keep_running)
                break;
        }

        stats.total_seconds = std::chrono::duration<double>(Clock::now() - loop_start).count();
        for (const std::unique_ptr<FrameSink>& sink : sinks_)
            sink->finish();
        return stats;
    }

} // namespace SushiTrack::Inference
