/**************************************************************************/
/* opencv_video_writer_sink.cpp                                           */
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
 * @file opencv_video_writer_sink.cpp
 * @brief Implements OpenCvVideoWriterSink.
 * @author Mustafa Garip
 */

#include <opencv/opencv_video_writer_sink.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include <opencv/track_overlay.hpp>

namespace SushiTrack::Inference
{
    /** @brief Holds the OpenCV VideoWriter instance and the overlay drawn into it. */
    struct OpenCvVideoWriterSink::Impl
    {
        cv::VideoWriter writer;
        TrackOverlay overlay;
    };

    OpenCvVideoWriterSink::OpenCvVideoWriterSink(const std::filesystem::path& output_path, int fps,
                                                 int width, int height)
        : impl_(std::make_unique<Impl>())
    {
        if (output_path.has_parent_path())
            std::filesystem::create_directories(output_path.parent_path());

        const int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');
        if (!impl_->writer.open(output_path.string(), fourcc, static_cast<double>(std::max(1, fps)),
                                cv::Size(width, height)))
        {
            throw std::runtime_error("cannot open output video for writing: " +
                                     output_path.string());
        }
    }

    OpenCvVideoWriterSink::~OpenCvVideoWriterSink() = default;

    bool OpenCvVideoWriterSink::on_frame(const FrameResult& result)
    {
        const FrameView& fv = result.frame;
        if (fv.data == nullptr || fv.width <= 0 || fv.height <= 0)
            return true;

        impl_->writer.write(impl_->overlay.render(result));
        return true;
    }

    void OpenCvVideoWriterSink::finish()
    {
        if (impl_->writer.isOpened())
            impl_->writer.release();
    }

} // namespace SushiTrack::Inference
