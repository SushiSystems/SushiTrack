/**************************************************************************/
/* test_last_observation_cost_calculator.cpp                              */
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
 * @file test_last_observation_cost_calculator.cpp
 * @brief Tests LastObservationCostCalculator.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <memory>

#include <gtest/gtest.h>

#include <SushiTrack/association/last_observation_cost_calculator.hpp>
#include <SushiTrack/filtering/kalman_filter.hpp>
#include <SushiTrack/tracking/tracklet.hpp>

#include "tolerance.hpp"
#include <support/tracklet_builders.hpp>

using namespace SushiTrack;

namespace
{
    /// @brief Rounded operations on the longest path from a box to its cost.
    constexpr std::size_t K_ROUNDED_OPERATIONS = 24;
} // namespace

/**
 * @brief A track seen at x 0 and then at x 30 has a filtered box between the two; the cost is
 *        that of the raw second box, whose IoU with a detection at x 60 is 1/2 at full height.
 */
TEST(Small_LastObservationCostCalculatorTest, CostIsMeasuredFromTheRawLastBox)
{
    const std::shared_ptr<Tracklet> track = make_t(0.f, 0.f, 90.f, 90.f);
    track->activate(std::make_unique<KalmanFilter>(), 1, 1);
    track->predict(1.0f);
    track->update(*make_t(30.f, 0.f, 90.f, 90.f), 2, true, false);
    ASSERT_LT(track->get_rect().x(), 30.f);
    const LastObservationCostCalculator calc;

    const float cost = calc.calculate_single(track, make_t(60.f, 0.f, 90.f, 90.f));

    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_relative_error<float>(cost, 0.5, K_ROUNDED_OPERATIONS)));
}

/** @brief A track no detection has touched is forbidden, even on top of the detection. */
TEST(Small_LastObservationCostCalculatorTest, TrackWithoutAnObservationIsForbidden)
{
    const LastObservationCostCalculator calc;

    EXPECT_GE(calc.calculate_single(make_t(0.f, 0.f, 90.f, 90.f), make_t(0.f, 0.f, 90.f, 90.f)),
              1.0e3f);
}
