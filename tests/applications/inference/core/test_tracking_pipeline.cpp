/**************************************************************************/
/* test_tracking_pipeline.cpp                                             */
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
 * @file test_tracking_pipeline.cpp
 * @brief Unit tests for TrackingPipeline frame stepping, empty frames and early stop.
 * @author Mustafa Garip
 */

#include <core/tracking_pipeline.hpp>
#include <core/mot_file_detector.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief In-memory FrameSource producing N synthetic frames at a given fps. */
        class MemoryFrameSource final : public FrameSource
        {
            public:
                MemoryFrameSource(int count, int fps) : count_(count), fps_(fps) {}

                bool next(Frame& out) override
                {
                    if (current_ >= count_)
                        return false;
                    ++current_;
                    out.frame_id = current_;
                    out.width = 4;
                    out.height = 4;
                    out.channels = 3;
                    out.pixels.assign(4 * 4 * 3, 128);
                    return true;
                }

                int fps() const noexcept override { return fps_; }
                int width() const noexcept override { return 4; }
                int height() const noexcept override { return 4; }
                int total_frames() const noexcept override { return count_; }

            private:
                int count_ = 0;
                int fps_ = 30;
                int current_ = 0;
        };

        /** @brief Records every update call, including empty frames and dt. */
        class SpyTracker final : public TrackerBridge::TrackerAdapter
        {
            public:
                std::string name() const override { return "spy"; }

                std::vector<TrackerBridge::TrackResult> update(
                    const std::vector<TrackerBridge::MOTDetection>& dets, float dt) override
                {
                    det_counts.push_back(dets.size());
                    dts.push_back(dt);
                    std::vector<TrackerBridge::TrackResult> out;
                    for (std::size_t i = 0; i < dets.size(); ++i)
                    {
                        out.push_back(TrackerBridge::TrackResult{
                            static_cast<int>(i + 1), dets[i].x, dets[i].y, dets[i].w, dets[i].h,
                            dets[i].score});
                    }
                    return out;
                }

                void set_frame_rate(int fps) override { configured_fps = fps; }

                int configured_fps = 0;
                std::vector<std::size_t> det_counts;
                std::vector<float> dts;
        };

        /** @brief Sink that requests pipeline stop after a configured frame limit. */
        class StopAfterSink final : public FrameSink
        {
            public:
                explicit StopAfterSink(int max_frames) : max_frames_(max_frames) {}

                bool on_frame(const FrameResult& /*result*/) override
                {
                    ++seen;
                    return seen < max_frames_;
                }

                void finish() override { finished = true; }

                int seen = 0;
                bool finished = false;

            private:
                int max_frames_ = 1;
        };
    } // namespace

    TEST(Small_TrackingPipelineTest, RunsAllFramesWithRealDtAndEmptyFrames)
    {
        const auto det_path = std::filesystem::temp_directory_path() / "st_pipe_test_det.txt";
        {
            std::ofstream out(det_path);
            out << "1,-1,10,20,30,40,0.9,1,-1,-1\n";
            out << "3,-1,12,22,30,40,0.85,1,-1,-1\n";
        }

        MemoryFrameSource source(3, 25);
        MotFileDetector detector(det_path);
        NullFeatureExtractor extractor;
        SpyTracker tracker;

        TrackingPipeline pipeline(source, detector, extractor, tracker, {});
        const PipelineStats stats = pipeline.run();

        EXPECT_EQ(tracker.configured_fps, 25);
        EXPECT_EQ(stats.frames_processed, 3u);
        ASSERT_EQ(tracker.det_counts.size(), 3u);
        EXPECT_EQ(tracker.det_counts[0], 1u);
        EXPECT_EQ(tracker.det_counts[1], 0u);
        EXPECT_EQ(tracker.det_counts[2], 1u);
        EXPECT_NEAR(tracker.dts[0], 1.0f / 25.0f, 1e-6f);

        std::filesystem::remove(det_path);
    }

    TEST(Small_TrackingPipelineTest, StopsWhenSinkReturnsFalseAndCallsFinish)
    {
        MemoryFrameSource source(5, 30);
        const auto det_path = std::filesystem::temp_directory_path() / "st_pipe_stop_det.txt";
        {
            std::ofstream out(det_path);
            out << "1,-1,1,2,3,4,0.9,1,-1,-1\n";
        }
        MotFileDetector detector(det_path);
        NullFeatureExtractor extractor;
        SpyTracker tracker;

        auto stop_sink = std::make_unique<StopAfterSink>(2);
        StopAfterSink* raw = stop_sink.get();
        std::vector<std::unique_ptr<FrameSink>> sinks;
        sinks.push_back(std::move(stop_sink));

        TrackingPipeline pipeline(source, detector, extractor, tracker, std::move(sinks));
        const PipelineStats stats = pipeline.run();

        EXPECT_EQ(stats.frames_processed, 2u);
        EXPECT_EQ(raw->seen, 2);
        EXPECT_TRUE(raw->finished);
        std::filesystem::remove(det_path);
    }
} // namespace SushiTrack::Inference
