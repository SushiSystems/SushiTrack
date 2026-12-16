/**************************************************************************/
/* test_frame_rate_meter.cpp                                              */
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
 * @file test_frame_rate_meter.cpp
 * @brief Unit tests for FrameRateMeter.
 * @author Mustafa Garip
 */

#include <core/frame_rate_meter.hpp>

#include <chrono>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Returns the time point @p milliseconds after the clock's epoch. */
        FrameRateMeter::Clock::time_point at(int milliseconds)
        {
            return FrameRateMeter::Clock::time_point(std::chrono::milliseconds(milliseconds));
        }
    } // namespace

    TEST(Small_FrameRateMeterTest, ReportsZeroBeforeASecondFrame)
    {
        FrameRateMeter meter;
        EXPECT_DOUBLE_EQ(meter.record(at(1000)), 0.0);
    }

    TEST(Small_FrameRateMeterTest, ReportsTheRateFramesArriveAt)
    {
        FrameRateMeter meter;
        (void)meter.record(at(1000));
        (void)meter.record(at(1125));
        EXPECT_NEAR(meter.record(at(1250)), 8.0, 1e-9);
    }

    TEST(Small_FrameRateMeterTest, ForgetsFramesOlderThanItsWindow)
    {
        FrameRateMeter meter;
        (void)meter.record(at(0));
        double rate = 0.0;
        for (int i = 0; i < 20; ++i)
            rate = meter.record(at(10000 + 100 * i));
        EXPECT_NEAR(rate, 10.0, 1e-9);
    }
} // namespace SushiTrack::Inference
