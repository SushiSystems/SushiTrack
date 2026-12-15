/**************************************************************************/
/* test_output_order.cpp                                                  */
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
 * @file test_output_order.cpp
 * @brief Tests the order in which sushitrack_update writes its tracks.
 * @author Mustafa Garip
 */

#include <vector>

#include <gtest/gtest.h>

#include <SushiTrack/c_api/sushitrack_c.h>

#include <support/c_detection_builders.hpp>

namespace
{
    constexpr int K_BOXES = 40;
    constexpr int K_CAPACITY = 128;

    /** @brief Returns @p count detections 200 px apart on the row at @p y, every @p stride slots. */
    std::vector<sushitrack_object_t> make_row(int count, int stride, float y)
    {
        std::vector<sushitrack_object_t> row;
        for (int i = 0; i < count; ++i)
            row.push_back(CDetections::make_det(100.0f + 200.0f * static_cast<float>(i * stride), y));
        return row;
    }

    /**
     * @brief Returns how many neighbouring tracks of one state stand against the order of their
     *        boxes from left to right.
     */
    int count_out_of_order(const std::vector<sushitrack_track_t>& tracks, int count)
    {
        int out_of_order = 0;
        for (int i = 1; i < count; ++i)
        {
            const sushitrack_track_t& before = tracks[static_cast<std::size_t>(i - 1)];
            const sushitrack_track_t& after = tracks[static_cast<std::size_t>(i)];
            out_of_order += before.state == after.state && before.x >= after.x ? 1 : 0;
        }
        return out_of_order;
    }

    /**
     * @brief Confirms 40 tracks, then shows every other one beside 20 new boxes, so one frame
     *        returns tracked, tentative and lost tracks. Returns that frame's tracks.
     */
    std::vector<sushitrack_track_t> mixed_frame()
    {
        sushitrack_params_t params{};
        sushitrack_get_default_params(&params);
        params.enable_tentative = 1;
        params.tentative_confirm_hits = 3;
        params.track_thresh = 0.1f;
        params.high_thresh = 0.2f;
        params.match_thresh = 0.9f;
        params.tentative_match_thresh = 0.9f;
        sushitrack_tracker_t handle = sushitrack_create(&params);

        std::vector<sushitrack_track_t> out(K_CAPACITY);
        const std::vector<sushitrack_object_t> all = make_row(K_BOXES, 1, 200.0f);
        for (int frame = 0; frame < 5; ++frame)
            CDetections::update_frame(handle, all.data(), K_BOXES, out.data(), K_CAPACITY, 0.04f);

        std::vector<sushitrack_object_t> mixed = make_row(K_BOXES / 2, 2, 200.0f);
        const std::vector<sushitrack_object_t> fresh = make_row(K_BOXES / 2, 1, 5000.0f);
        mixed.insert(mixed.end(), fresh.begin(), fresh.end());
        const int count = CDetections::update_frame(handle, mixed.data(), static_cast<int>(mixed.size()),
                                                    out.data(), K_CAPACITY, 0.04f);
        out.resize(static_cast<std::size_t>(count < 0 ? 0 : count));
        sushitrack_destroy(handle);
        return out;
    }
} // namespace

/**
 * @brief Tracks of one state are written in the order the tracker holds them, which for boxes
 *        first seen left to right is left to right.
 */
TEST(Small_SushiTrackCOutputOrderTest, TracksOfOneStateKeepTheTrackerOrder)
{
    const std::vector<sushitrack_track_t> tracks = mixed_frame();

    ASSERT_GE(tracks.size(), static_cast<std::size_t>(K_BOXES));
    EXPECT_EQ(count_out_of_order(tracks, static_cast<int>(tracks.size())), 0);
}
