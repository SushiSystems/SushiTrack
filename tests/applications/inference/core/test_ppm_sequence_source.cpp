/**************************************************************************/
/* test_ppm_sequence_source.cpp                                           */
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
 * @file test_ppm_sequence_source.cpp
 * @brief Unit tests for PpmSequenceSource reading binary P6 PPM frames into BGR8.
 * @author Mustafa Garip
 */

#include <core/ppm_sequence_source.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_PpmSequenceSourceTest, ReadsSortedFramesAndConvertsRgbToBgr)
    {
        const auto tmp = std::filesystem::temp_directory_path() / "st_ppm_seq_test";
        std::filesystem::remove_all(tmp);
        std::filesystem::create_directories(tmp);
        {
            std::ofstream out(tmp / "0001.ppm", std::ios::binary);
            out << "P6\n2 1\n255\n";
            const std::uint8_t rgb[6] = {10, 20, 30, 40, 50, 60};
            out.write(reinterpret_cast<const char*>(rgb), 6);
        }

        PpmSequenceSource source(tmp, 25);
        EXPECT_EQ(source.fps(), 25);
        EXPECT_EQ(source.width(), 2);
        EXPECT_EQ(source.height(), 1);
        EXPECT_EQ(source.total_frames(), 1);

        Frame frame;
        ASSERT_TRUE(source.next(frame));
        EXPECT_EQ(frame.frame_id, 1);
        ASSERT_EQ(frame.pixels.size(), 6u);
        EXPECT_EQ(frame.pixels[0], 30);
        EXPECT_EQ(frame.pixels[1], 20);
        EXPECT_EQ(frame.pixels[2], 10);
        EXPECT_FALSE(source.next(frame));

        std::filesystem::remove_all(tmp);
    }
} // namespace SushiTrack::Inference
