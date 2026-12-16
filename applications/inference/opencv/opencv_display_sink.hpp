/**************************************************************************/
/* opencv_display_sink.hpp                                                */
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
 * @file opencv_display_sink.hpp
 * @brief Declares OpenCvDisplaySink for drawing tracks into a live preview window.
 * @author Mustafa Garip
 */

#pragma once

#include <memory>
#include <string>

#include <core/frame_sink.hpp>

namespace SushiTrack::Inference
{
    class TrackOverlay;

    /** @brief Draws confirmed tracks onto a preview window; ESC or 'q' requests pipeline stop. */
    class OpenCvDisplaySink final : public FrameSink
    {
        public:
            /** @brief Creates a display sink showing @p window_title. */
            explicit OpenCvDisplaySink(std::string window_title = "SushiTrack");

            /** @brief Releases the overlay. */
            ~OpenCvDisplaySink() override;

            /** @brief Renders @p result and returns false when the user quits. */
            [[nodiscard]] bool on_frame(const FrameResult& result) override;

            /** @brief Closes OpenCV preview windows. */
            void finish() override;

        private:
            std::string title_;                      /**< Window caption. */
            std::unique_ptr<TrackOverlay> overlay_;  /**< Draws each frame. */
            bool window_open_ = false;               /**< Whether the window was created. */
    };

} // namespace SushiTrack::Inference
