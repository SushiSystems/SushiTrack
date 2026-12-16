/**************************************************************************/
/* opencv_video_source.cpp                                                */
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
 * @file opencv_video_source.cpp
 * @brief Implements OpenCvVideoSource.
 * @author Mustafa Garip
 */

#include <opencv/opencv_video_source.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <stdexcept>

#include <opencv2/videoio.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Returns true when @p text consists solely of ASCII decimal digits. */
        bool is_camera_index(const std::string& text)
        {
            return !text.empty() &&
                   std::all_of(text.begin(), text.end(),
                               [](unsigned char c) { return std::isdigit(c) != 0; });
        }
    } // namespace

    /** @brief Holds the OpenCV VideoCapture and reusable decode matrix. */
    struct OpenCvVideoSource::Impl
    {
        cv::VideoCapture capture;
        cv::Mat mat;
    };

    OpenCvVideoSource::OpenCvVideoSource(const std::string& source)
        : impl_(std::make_unique<Impl>())
    {
        if (is_camera_index(source))
        {
            is_camera_ = true;
            impl_->capture.open(std::stoi(source));
        }
        else
        {
            impl_->capture.open(source);
        }

        if (!impl_->capture.isOpened())
            throw std::runtime_error("cannot open video source: " + source);

        const double raw_fps = impl_->capture.get(cv::CAP_PROP_FPS);
        fps_ = (std::isfinite(raw_fps) && raw_fps >= 1.0) ? static_cast<int>(std::lround(raw_fps))
                                                          : 30;
        width_ = static_cast<int>(impl_->capture.get(cv::CAP_PROP_FRAME_WIDTH));
        height_ = static_cast<int>(impl_->capture.get(cv::CAP_PROP_FRAME_HEIGHT));
        if (!is_camera_)
        {
            const double count = impl_->capture.get(cv::CAP_PROP_FRAME_COUNT);
            total_frames_ = (std::isfinite(count) && count > 0.0) ? static_cast<int>(count) : -1;
        }
    }

    OpenCvVideoSource::~OpenCvVideoSource() = default;

    bool OpenCvVideoSource::next(Frame& out)
    {
        if (!impl_->capture.read(impl_->mat) || impl_->mat.empty())
            return false;

        ++frame_id_;
        const cv::Mat& m = impl_->mat;
        width_ = m.cols;
        height_ = m.rows;

        out.frame_id = frame_id_;
        out.width = m.cols;
        out.height = m.rows;
        out.channels = m.channels();
        out.format = PixelFormat::Bgr8;
        const std::size_t row_bytes =
            static_cast<std::size_t>(m.cols) * static_cast<std::size_t>(m.channels());
        out.row_stride_bytes = row_bytes;
        out.pixels.resize(static_cast<std::size_t>(m.rows) * row_bytes);

        if (m.isContinuous())
        {
            std::memcpy(out.pixels.data(), m.data, out.pixels.size());
        }
        else
        {
            for (int y = 0; y < m.rows; ++y)
                std::memcpy(out.pixels.data() + static_cast<std::size_t>(y) * row_bytes, m.ptr(y),
                            row_bytes);
        }
        return true;
    }

} // namespace SushiTrack::Inference
