/**************************************************************************/
/* test_height_iou_cost_calculator.cpp                                    */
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
 * @file test_height_iou_cost_calculator.cpp
 * @brief Tests HeightIoUCostCalculator.
 * @author Mustafa Garip
 */

#include <cstddef>

#include <gtest/gtest.h>

#include <SushiTrack/association/height_iou_cost_calculator.hpp>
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
 * @brief The cost of two 90 x 90 boxes 30 px apart vertically is the hand value: the IoU is
 *        (90 * 60) / (2 * 8100 - 5400) = 1/2, they share 60 of 120 px of height, so the cost is
 *        1 - 1/2 * 1/2.
 */
TEST(Small_HeightIoUCostCalculatorTest, CostOfAVerticalOffsetIsTheHandValue)
{
    const HeightIoUCostCalculator calc;

    const float cost =
        calc.calculate_single(make_t(0.f, 0.f, 90.f, 90.f), make_t(0.f, 30.f, 90.f, 90.f));

    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_relative_error<float>(cost, 0.75, K_ROUNDED_OPERATIONS)));
}

/** @brief A sideways offset keeps the full shared height, so the cost is 1 minus the IoU of 1/2. */
TEST(Small_HeightIoUCostCalculatorTest, CostOfASidewaysOffsetIsThePlainIoUCost)
{
    const HeightIoUCostCalculator calc;

    const float cost =
        calc.calculate_single(make_t(0.f, 0.f, 90.f, 90.f), make_t(30.f, 0.f, 90.f, 90.f));

    EXPECT_TRUE(TestSupport::is_within(
        TestSupport::measure_relative_error<float>(cost, 0.5, K_ROUNDED_OPERATIONS)));
}

/** @brief Boxes that do not overlap cost exactly 1. */
TEST(Small_HeightIoUCostCalculatorTest, CostOfSeparateBoxesIsOne)
{
    const HeightIoUCostCalculator calc;

    EXPECT_EQ(calc.calculate_single(make_t(0.f, 0.f, 90.f, 90.f), make_t(300.f, 300.f, 90.f, 90.f)),
              1.0f);
}

/** @brief A pair whose areas differ by more than the allowed ratio is forbidden. */
TEST(Small_HeightIoUCostCalculatorTest, PairBeyondTheAreaRatioIsForbidden)
{
    const HeightIoUCostCalculator calc(/*max_area_ratio=*/4.0f);

    EXPECT_GE(calc.calculate_single(make_t(0.f, 0.f, 90.f, 90.f), make_t(0.f, 0.f, 30.f, 30.f)),
              1.0e3f);
}
