/**************************************************************************/
/* gating_log_fixture.hpp                                                 */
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
 * @file gating_log_fixture.hpp
 * @brief Declares GatingLogFixture, which counts the gating log lines of one cost matrix call.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <SushiTrack/association/cost_matrix.hpp>
#include <SushiTrack/filtering/kalman_filter.hpp>
#include <SushiTrack/logging/logger.hpp>
#include <SushiTrack/tracking/tracklet.hpp>

#include <support/captured_log.hpp>

namespace SushiTrack
{
    /**
     * @brief Counts the gating log lines a calculator writes for one track and three far
     *        detections.
     *
     * The line is TRACE, which a release build compiles out; there the line check is skipped.
     */
    class GatingLogFixture : public ::testing::Test
    {
        protected:
            /// @brief Collects the records of each test.
            std::unique_ptr<CapturedLog> log_ = std::make_unique<CapturedLog>();

            /** @brief Activates and predicts a track so that its Kalman gate is live. */
            static std::shared_ptr<Tracklet> live(std::shared_ptr<Tracklet> track)
            {
                track->activate(std::make_unique<KalmanFilter>(), 1, 1);
                track->predict();
                return track;
            }

            /**
             * @brief Expects three sentinel cells, then one line counting all three pairs; skips
             *        the line check where TRACE is compiled out.
             */
            void expect_one_line_for_three_gated_pairs(const CostMatrix& m) const
            {
                for (std::size_t j = 0; j < 3; ++j)
                    EXPECT_GE(m(0, j), 1e3f);

                if (K_LOG_LEVEL_CEILING != SushiLog::LogLevel::Trace)
                    GTEST_SKIP() << "TRACE is compiled out of this build; the line is not written.";
                EXPECT_EQ(log_->count("gated out"), 1);
                EXPECT_NE(log_->last("gated out").find("3 of 3"), std::string::npos)
                    << "logged: " << log_->last("gated out");
            }
    };
} // namespace SushiTrack
