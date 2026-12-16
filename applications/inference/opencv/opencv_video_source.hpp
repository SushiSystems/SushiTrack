/**************************************************************************/
/* opencv_video_source.hpp                                                */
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
 * @file opencv_video_source.hpp
 * @brief Declares OpenCvVideoSource wrapping cv::VideoCapture behind FrameSource.
 * @author Mustafa Garip
 */

#pragma once

#include <memory>
#include <string>

#include <core/frame_source.hpp>

namespace SushiTrack::Inference
{
    /** @brief Reads frames from a video file or live camera index via OpenCV. */
    class OpenCvVideoSource final : public FrameSource
    {
        public:
            /**
             * @brief Opens a video file path or numeric camera index.
             * @throws std::runtime_error When the source cannot be opened.
             */
            explicit OpenCvVideoSource(const std::string& source);

            /** @brief Releases the underlying cv::VideoCapture. */
            ~OpenCvVideoSource() override;

            /** @brief Decodes the next BGR8 frame into @p out. */
            [[nodiscard]] bool next(Frame& out) override;

            /** @brief Returns stream FPS (defaults to 30 when unreported). */
            [[nodiscard]] int fps() const noexcept override { return fps_; }

            /** @brief Returns frame width in pixels. */
            [[nodiscard]] int width() const noexcept override { return width_; }

            /** @brief Returns frame height in pixels. */
            [[nodiscard]] int height() const noexcept override { return height_; }

            /** @brief Returns frame count, or -1 for live cameras. */
            [[nodiscard]] int total_frames() const noexcept override { return total_frames_; }

            /** @brief Returns true when opened from a numeric camera index. */
            [[nodiscard]] bool is_live_camera() const noexcept { return is_camera_; }

        private:
            struct Impl;
            std::unique_ptr<Impl> impl_; /**< Hides cv::VideoCapture from callers. */
            int fps_ = 30;               /**< Stream frame rate. */
            int width_ = 0;              /**< Frame width. */
            int height_ = 0;             /**< Frame height. */
            int total_frames_ = -1;      /**< Total frames, or -1 for live streams. */
            int frame_id_ = 0;           /**< 1-based counter of read frames. */
            bool is_camera_ = false;     /**< Whether source was a camera index. */
    };

} // namespace SushiTrack::Inference
