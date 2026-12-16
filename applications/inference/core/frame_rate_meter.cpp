/**************************************************************************/
/* frame_rate_meter.cpp                                                   */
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
 * @file frame_rate_meter.cpp
 * @brief Implements FrameRateMeter.
 * @author Mustafa Garip
 */

#include <core/frame_rate_meter.hpp>

#include <cstddef>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Number of frame times the rate is averaged over. */
        constexpr std::size_t K_WINDOW_FRAMES = 20;
    } // namespace

    double FrameRateMeter::record(Clock::time_point now)
    {
        stamps_.push_back(now);
        if (stamps_.size() > K_WINDOW_FRAMES)
            stamps_.pop_front();
        const double seconds =
            std::chrono::duration<double>(stamps_.back() - stamps_.front()).count();
        if (seconds <= 0.0)
            return 0.0;
        return static_cast<double>(stamps_.size() - 1) / seconds;
    }

} // namespace SushiTrack::Inference
