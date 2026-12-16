/**************************************************************************/
/* profile_sink.cpp                                                       */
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
 * @file profile_sink.cpp
 * @brief Implements ProfileFrameSink.
 * @author Mustafa Garip
 */

#include <core/profile_sink.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Default frame estimate when profiling a live stream with unknown length. */
        constexpr std::size_t K_LIVE_FRAME_ESTIMATE = 1000;
    } // namespace

    ProfileFrameSink::ProfileFrameSink(const std::filesystem::path& folder,
                                       const std::string& tracker_name,
                                       const std::string& stream_name, std::size_t expected_frames)
        : recorder_(folder, tracker_name, stream_name,
                    expected_frames > 0 ? expected_frames : K_LIVE_FRAME_ESTIMATE)
    {

    }

    void ProfileFrameSink::on_frame_begin(int /*frame_id*/)
    {
        recorder_.begin_frame();
    }

    bool ProfileFrameSink::on_frame(const FrameResult& /*result*/)
    {
        return true;
    }

    void ProfileFrameSink::finish()
    {
        if (!finished_)
        {
            recording_ = recorder_.finish();
            finished_ = true;
        }
    }

} // namespace SushiTrack::Inference
