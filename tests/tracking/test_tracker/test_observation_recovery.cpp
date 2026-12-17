/**************************************************************************/
/* test_observation_recovery.cpp                                          */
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
 * @file test_observation_recovery.cpp
 * @brief Tests the recovery of lost tracks at their last observed box.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiTrack/c_api/sushitrack_c.h>

#include <support/c_detection_builders.hpp>

using namespace CDetections;

namespace
{
    constexpr int K_FEATURE_SIZE = 8;       ///< Length of an appearance feature.
    constexpr float K_FRAME_SECONDS = 0.04f; ///< Frame interval at 25 fps.
    constexpr float K_LAST_X = 130.0f;      ///< Left edge of the last box before the gap.
    constexpr float K_FAR_X = 900.0f;       ///< Left edge of a box no motion reaches.
} // namespace

/**
 * @brief A box moves right by 6 px per frame and then hides for 15 frames, so its predicted box
 *        is over 90 px ahead and no longer overlaps the last observed one, which is 50 px wide.
 */
class Small_TrackerObservationRecoveryTest : public ::testing::Test
{
    protected:
        sushitrack_tracker_t hdl_ = nullptr;
        std::vector<sushitrack_track_t> out_ = std::vector<sushitrack_track_t>(8);
        std::vector<float> own_feature_ = one_hot_feature(K_FEATURE_SIZE, 0);
        std::vector<float> other_feature_ = one_hot_feature(K_FEATURE_SIZE, 1);

        /** @brief Creates the tracker, runs the scene up to the gap's end and returns the id. */
        int64_t run_until_reappearance(float observation_recovery_thresh, bool enable_reid)
        {
            sushitrack_params_t params{};
            sushitrack_get_default_params(&params);
            params.iou_type = 0;
            params.enable_reid = enable_reid ? 1 : 0;
            params.observation_recovery_thresh = observation_recovery_thresh;
            hdl_ = sushitrack_create(&params);

            int64_t id = -1;
            for (float x = 100.0f; x <= K_LAST_X; x += 6.0f)
            {
                const sushitrack_object_t seen =
                    make_det_with_feat(x, 200.0f, own_feature_.data(), K_FEATURE_SIZE);
                if (update_frame(hdl_, seen, out_.data(), 8, K_FRAME_SECONDS) > 0)
                    id = out_[0].track_id;
            }
            for (int frame = 0; frame < 15; ++frame)
                update_frame(hdl_, nullptr, 0, out_.data(), 8, K_FRAME_SECONDS);
            return id;
        }

        void TearDown() override
        {
            sushitrack_destroy(hdl_);
        }
};

/** @brief An object that returns where it was last seen keeps its id with the stage on. */
TEST_F(Small_TrackerObservationRecoveryTest, ObjectBackAtItsLastBoxKeepsItsId)
{
    const int64_t id = run_until_reappearance(0.7f, false);
    ASSERT_NE(id, -1);

    const int n = update_frame(hdl_, make_det(K_LAST_X, 200.0f), out_.data(), 8, K_FRAME_SECONDS);

    const sushitrack_track_t* recovered = find_by_id(out_, n, id);
    ASSERT_NE(recovered, nullptr);
    EXPECT_EQ(recovered->state, K_TRACKED);
}

/** @brief A threshold of 0 turns the stage off: the same object does not resume its track. */
TEST_F(Small_TrackerObservationRecoveryTest, ZeroThresholdLeavesTheTrackLost)
{
    const int64_t id = run_until_reappearance(0.0f, false);
    ASSERT_NE(id, -1);

    const int n = update_frame(hdl_, make_det(K_LAST_X, 200.0f), out_.data(), 8, K_FRAME_SECONDS);

    const sushitrack_track_t* lost = find_by_id(out_, n, id);
    EXPECT_TRUE(lost == nullptr || lost->state == K_LOST);
}

/**
 * @brief A track recovered by appearance is not matched again at its last box: it stays with the
 *        detection that looks like it.
 */
TEST_F(Small_TrackerObservationRecoveryTest, TrackRecoveredByAppearanceIsNotMovedToItsLastBox)
{
    const int64_t id = run_until_reappearance(0.7f, true);
    ASSERT_NE(id, -1);
    const sushitrack_object_t detections[2] = {
        make_det_with_feat(K_FAR_X, 200.0f, own_feature_.data(), K_FEATURE_SIZE),
        make_det_with_feat(K_LAST_X, 200.0f, other_feature_.data(), K_FEATURE_SIZE)};

    const int n = update_frame(hdl_, detections, 2, out_.data(), 8, K_FRAME_SECONDS);

    const sushitrack_track_t* recovered = find_by_id(out_, n, id);
    ASSERT_NE(recovered, nullptr);
    EXPECT_EQ(recovered->state, K_TRACKED);
    EXPECT_GT(recovered->x, 0.5f * (K_LAST_X + K_FAR_X));
}
