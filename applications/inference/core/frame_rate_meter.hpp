/**************************************************************************/
/* frame_rate_meter.hpp                                                   */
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
 * @file frame_rate_meter.hpp
 * @brief Declares FrameRateMeter, which measures frames per second.
 * @author Mustafa Garip
 */

#pragma once

#include <chrono>
#include <deque>

namespace SushiTrack::Inference
{
    /** @brief Measures frames per second over the most recent frames. */
    class FrameRateMeter final
    {
        public:
            using Clock = std::chrono::steady_clock;

            /** @brief Records a frame at @p now and returns the rate, or 0 before two frames. */
            [[nodiscard]] double record(Clock::time_point now);

        private:
            std::deque<Clock::time_point> stamps_; /**< Times of the most recent frames. */
    };

} // namespace SushiTrack::Inference
