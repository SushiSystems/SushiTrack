/**************************************************************************/
/* opencv_video_writer_sink.hpp                                           */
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
 * @file opencv_video_writer_sink.hpp
 * @brief Declares OpenCvVideoWriterSink for encoding annotated output videos.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <memory>

#include <core/frame_sink.hpp>

namespace SushiTrack::Inference
{
    /** @brief Encodes annotated frames to an output video file via cv::VideoWriter. */
    class OpenCvVideoWriterSink final : public FrameSink
    {
        public:
            /**
             * @brief Opens an output video writer at @p output_path.
             * @throws std::runtime_error When the writer cannot be opened.
             */
            OpenCvVideoWriterSink(const std::filesystem::path& output_path, int fps, int width,
                                  int height);

            /** @brief Releases the underlying cv::VideoWriter. */
            ~OpenCvVideoWriterSink() override;

            /** @brief Draws tracks onto the frame and appends it to the video stream. */
            [[nodiscard]] bool on_frame(const FrameResult& result) override;

            /** @brief Flushes and closes the video writer. */
            void finish() override;

        private:
            struct Impl;
            std::unique_ptr<Impl> impl_; /**< Hides cv::VideoWriter from callers. */
    };

} // namespace SushiTrack::Inference
