/**************************************************************************/
/* test_mot_writers.cpp                                                   */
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
 * @file test_mot_writers.cpp
 * @brief Unit tests for MotDetectionWriterSink and MotPredictionWriterSink.
 * @author Mustafa Garip
 */

#include <core/mot_writers.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_MotWritersTest, WritesMotChallengeLinesAndFlushesOnFinish)
    {
        const auto tmp = std::filesystem::temp_directory_path() / "st_mot_writers_test";
        std::filesystem::create_directories(tmp);
        const auto det_file = tmp / "det.txt";
        const auto pred_file = tmp / "pred.txt";

        std::vector<TrackerBridge::MOTDetection> dets{
            TrackerBridge::MOTDetection{10.0f, 20.0f, 30.0f, 40.0f, 0.9f, 1, {}}};
        std::vector<TrackerBridge::TrackResult> tracks{
            TrackerBridge::TrackResult{7, 11.0f, 21.0f, 30.0f, 40.0f, 0.9f}};
        FrameResult result;
        result.frame_id = 2;
        result.detections = &dets;
        result.tracks = &tracks;

        {
            MotDetectionWriterSink det_sink(det_file);
            MotPredictionWriterSink pred_sink(pred_file);
            EXPECT_TRUE(det_sink.on_frame(result));
            EXPECT_TRUE(pred_sink.on_frame(result));
            det_sink.finish();
            pred_sink.finish();
        }

        {
            std::ifstream det_in(det_file);
            std::string det_line;
            ASSERT_TRUE(std::getline(det_in, det_line));
            EXPECT_NE(det_line.find("2,-1,"), std::string::npos);

            std::ifstream pred_in(pred_file);
            std::string pred_line;
            ASSERT_TRUE(std::getline(pred_in, pred_line));
            EXPECT_NE(pred_line.find("2,7,"), std::string::npos);
        }

        std::filesystem::remove_all(tmp);
    }
} // namespace SushiTrack::Inference
