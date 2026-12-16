/**************************************************************************/
/* profile_sink.hpp                                                       */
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
 * @file profile_sink.hpp
 * @brief Declares ProfileFrameSink, recording unified SushiProfiler frame timelines.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

#include <frame_recorder.hpp>
#include <core/frame_sink.hpp>

namespace SushiTrack::Inference
{
    /** @brief Marks one `sushitrack.frame` period per frame and writes `.sprec.json` on finish. */
    class ProfileFrameSink final : public FrameSink
    {
        public:
            /**
             * @brief Opens a SushiProfiler session writing to @p folder.
             * @param expected_frames Expected frame count (0 uses a safe default).
             */
            ProfileFrameSink(const std::filesystem::path& folder, const std::string& tracker_name,
                             const std::string& stream_name, std::size_t expected_frames);

            /** @brief Marks the start of the frame's profiling period. */
            void on_frame_begin(int frame_id) override;

            /** @brief Continues the pipeline unconditionally. */
            [[nodiscard]] bool on_frame(const FrameResult& result) override;

            /** @brief Stops the session and writes the `.sprec.json` record file. */
            void finish() override;

            /** @brief Returns the recording summary produced by finish(). */
            [[nodiscard]] const MOTEngine::FrameRecording& recording() const noexcept
            {
                return recording_;
            }

        private:
            MOTEngine::FrameRecorder recorder_; /**< Owns the active SushiProfiler session. */
            MOTEngine::FrameRecording recording_{}; /**< Written record metadata. */
            bool finished_ = false;                 /**< Guards against double finish(). */
    };

} // namespace SushiTrack::Inference
