/**************************************************************************/
/* test_gated_state_predictor.cpp                                         */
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
 * @file test_gated_state_predictor.cpp
 * @brief Tests that every registered GatedStatePredictor gates its own start in and a far box out.
 * @author Mustafa Garip
 */

#include <memory>

#include <gtest/gtest.h>

#include <SushiTrack/filtering/gated_state_predictor.hpp>
#include <SushiTrack/filtering/kalman_filter_registry.hpp>
#include <SushiTrack/filtering/kalman_types.hpp>

#include <filtering/measurement_builders.hpp>
#include <support/kalman_registry_builders.hpp>
#include "tolerance.hpp"

using namespace SushiTrack;

namespace
{
    /** @brief Runs each registered Kalman type: 0 linear, 1 NSA, 2 IMM. */
    class Small_GatedStatePredictorTest : public ::testing::TestWithParam<int>
    {
    };
} // namespace

/**
 * @brief After one predict step, the start box is in the gate and a box 5000 px away is not.
 */
TEST_P(Small_GatedStatePredictorTest, GatesItsStartInAndAFarBoxOut)
{
    const std::unique_ptr<KalmanFilterRegistry> registry = TestSupport::library_kalman_registry();
    std::unique_ptr<GatedStatePredictor> filter = registry->create(GetParam(), false);
    ASSERT_NE(filter, nullptr);

    KalmanTypes::StateMean mean;
    KalmanTypes::StateCov covariance;
    const KalmanTypes::DetectBox start = make_box(100.f, 200.f, 50.f, 80.f);
    filter->initiate(mean, covariance, start, 0.9f);
    filter->predict(mean, covariance, 1.0f);

    EXPECT_TRUE(filter->is_in_gate(mean, covariance, start, 9.4877f, 0.9f));
    EXPECT_FALSE(
        filter->is_in_gate(mean, covariance, make_box(5100.f, 200.f, 50.f, 80.f), 9.4877f, 0.9f));
}

/**
 * @brief The covariance stays symmetric through a predict and an update, up to rounding.
 *
 * Bound: 32 u max|P|, u the float roundoff. An entry of F P F^T sums 16 rounded terms and the
 * rows of F sum to at most 2, so mirrored entries differ by at most 2 * 16 u * 4 max|P|; K S K^T
 * adds at most 2 * 12 u max|P|. The total, under 152 u max|P|, fits the helper's 16 * 32 u.
 */
TEST_P(Small_GatedStatePredictorTest, CovarianceStaysSymmetric)
{
    const std::unique_ptr<KalmanFilterRegistry> registry = TestSupport::library_kalman_registry();
    std::unique_ptr<GatedStatePredictor> filter = registry->create(GetParam(), false);
    ASSERT_NE(filter, nullptr);

    KalmanTypes::StateMean mean;
    KalmanTypes::StateCov covariance;
    filter->initiate(mean, covariance, make_box(100.f, 200.f, 50.f, 80.f), 0.9f);
    filter->predict(mean, covariance, 1.0f);
    filter->update(mean, covariance, make_box(104.f, 201.f, 50.f, 80.f), 0.9f);

    const double largest_entry = covariance.cwiseAbs().maxCoeff();
    const double asymmetry = (covariance - covariance.transpose()).cwiseAbs().maxCoeff();
    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        asymmetry, 0.0, 32.0 * TestSupport::unit_roundoff<float>() * largest_entry)));
}

INSTANTIATE_TEST_SUITE_P(EveryRegisteredType, Small_GatedStatePredictorTest,
                         ::testing::Values(0, 1, 2));
