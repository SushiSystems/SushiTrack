/**************************************************************************/
/* test_profile_sink.cpp                                                  */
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
 * @file test_profile_sink.cpp
 * @brief Unit tests for ProfileSink lifecycle and JSON output.
 * @author Mustafa Garip
 */

#include <core/profile_sink.hpp>

#include <filesystem>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_ProfileSinkTest, AcceptsFramesAndFinishesWithoutThrowing)
    {
        const auto out_dir = std::filesystem::temp_directory_path() / "st_profile_sink_test";
        std::filesystem::remove_all(out_dir);
        ProfileFrameSink sink(out_dir, "sushitrack", "stream", 1);
        FrameResult result;
        result.frame_id = 1;
        result.dt = 1.0f / 30.0f;
        sink.on_frame_begin(1);
        EXPECT_TRUE(sink.on_frame(result));
        EXPECT_NO_THROW(sink.finish());
        std::filesystem::remove_all(out_dir);
    }
} // namespace SushiTrack::Inference
