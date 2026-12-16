/**************************************************************************/
/* track_overlay.hpp                                                      */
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
 * @file track_overlay.hpp
 * @brief Declares TrackOverlay, which draws tracking results onto a frame.
 * @author Mustafa Garip
 */

#pragma once

#include <deque>
#include <unordered_map>

#include <core/frame_sink.hpp>

namespace cv
{
    class Mat;
} // namespace cv

namespace SushiTrack::Inference
{
    /** @brief Draws boxes, ids, motion trails and a status panel for one stream of frames. */
    class TrackOverlay final
    {
        public:
            /** @brief Returns a BGR copy of @p result's frame with its tracks drawn on it. */
            [[nodiscard]] cv::Mat render(const FrameResult& result);

        private:
            /** @brief A position in frame pixels. */
            struct FootPoint
            {
                int x = 0; /**< Column. */
                int y = 0; /**< Row. */
            };

            /** @brief Recent foot points of one track. */
            struct Trail
            {
                std::deque<FootPoint> points; /**< Oldest first. */
                int last_frame = 0;           /**< Frame the track was last seen in. */
            };

            /** @brief Appends this frame's foot points and drops trails of tracks long gone. */
            void update_trails(const FrameResult& result);

            std::unordered_map<int, Trail> trails_; /**< Trails by track id. */
    };

} // namespace SushiTrack::Inference
