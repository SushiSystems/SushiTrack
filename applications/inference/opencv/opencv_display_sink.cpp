/**************************************************************************/
/* opencv_display_sink.cpp                                                */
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
 * @file opencv_display_sink.cpp
 * @brief Implements OpenCvDisplaySink.
 * @author Mustafa Garip
 */

#include <opencv/opencv_display_sink.hpp>

#include <algorithm>
#include <utility>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>

#include <opencv/track_overlay.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Widest the preview window opens; the user can resize it afterwards. */
        constexpr int K_MAX_WINDOW_WIDTH = 1280;
    } // namespace

    OpenCvDisplaySink::OpenCvDisplaySink(std::string window_title)
        : title_(std::move(window_title)), overlay_(std::make_unique<TrackOverlay>())
    {

    }

    OpenCvDisplaySink::~OpenCvDisplaySink() = default;

    bool OpenCvDisplaySink::on_frame(const FrameResult& result)
    {
        if (result.frame.data == nullptr || result.frame.width <= 0 || result.frame.height <= 0)
            return true;
        const cv::Mat canvas = overlay_->render(result);
        if (!window_open_)
        {
            const int width = std::min(canvas.cols, K_MAX_WINDOW_WIDTH);
            cv::namedWindow(title_, cv::WINDOW_NORMAL | cv::WINDOW_KEEPRATIO);
            cv::resizeWindow(title_, width, canvas.rows * width / canvas.cols);
            window_open_ = true;
        }
        cv::imshow(title_, canvas);
        const int key = cv::waitKey(1) & 0xFF;
        return key != 27 && key != 'q' && key != 'Q';
    }

    void OpenCvDisplaySink::finish()
    {
        cv::destroyAllWindows();
    }

} // namespace SushiTrack::Inference
