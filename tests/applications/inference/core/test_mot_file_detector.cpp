/**************************************************************************/
/* test_mot_file_detector.cpp                                             */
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
 * @file test_mot_file_detector.cpp
 * @brief Unit tests for MotFileDetector frame replay and class filtering.
 * @author Mustafa Garip
 */

#include <core/mot_file_detector.hpp>

#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_MotFileDetectorTest, ReplaysPerFrameAndAppliesClassFilter)
    {
        const auto det_path = std::filesystem::temp_directory_path() / "st_mot_file_det_test.txt";
        {
            std::ofstream out(det_path);
            out << "1,-1,10,20,30,40,0.9,1,-1,-1\n";
            out << "1,-1,50,60,20,25,0.8,2,-1,-1\n";
            out << "3,-1,12,22,30,40,0.85,1,-1,-1\n";
        }

        DetectionFilter filter;
        filter.allowed_classes = {1};
        MotFileDetector detector(det_path, filter);

        FrameView empty{};
        std::vector<TrackerBridge::MOTDetection> dets;
        detector.detect(1, empty, dets);
        ASSERT_EQ(dets.size(), 1u);
        EXPECT_FLOAT_EQ(dets[0].x, 10.0f);

        detector.detect(2, empty, dets);
        EXPECT_TRUE(dets.empty());

        detector.detect(3, empty, dets);
        EXPECT_EQ(dets.size(), 1u);

        std::filesystem::remove(det_path);
    }
} // namespace SushiTrack::Inference
