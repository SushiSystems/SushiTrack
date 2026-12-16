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

#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Deterministic per-track BGR colour derived from track_id. */
        cv::Scalar track_colour(int track_id)
        {
            const int r = (37 * track_id + 17) % 200 + 55;
            const int g = (67 * track_id + 89) % 200 + 55;
            const int b = (97 * track_id + 43) % 200 + 55;
            return cv::Scalar(b, g, r);
        }

        /** @brief Copies FrameView into a writable BGR cv::Mat and draws tracks and HUD. */
        cv::Mat draw_result(const FrameResult& result)
        {
            const FrameView& fv = result.frame;
            cv::Mat canvas;
            const int type = fv.channels == 1 ? CV_8UC1 : CV_8UC3;
            cv::Mat wrapped(fv.height, fv.width, type, const_cast<std::uint8_t*>(fv.data),
                            fv.effective_stride());
            if (fv.channels == 3 && fv.format == PixelFormat::Rgb8)
                cv::cvtColor(wrapped, canvas, cv::COLOR_RGB2BGR);
            else if (fv.channels == 1)
                cv::cvtColor(wrapped, canvas, cv::COLOR_GRAY2BGR);
            else
                canvas = wrapped.clone();

            if (result.tracks != nullptr)
            {
                for (const TrackerBridge::TrackResult& t : *result.tracks)
                {
                    const cv::Scalar colour = track_colour(t.track_id);
                    const cv::Rect box(static_cast<int>(std::lround(t.x)),
                                       static_cast<int>(std::lround(t.y)),
                                       static_cast<int>(std::lround(t.w)),
                                       static_cast<int>(std::lround(t.h)));
                    cv::rectangle(canvas, box, colour, 2);
                    const std::string caption = "ID " + std::to_string(t.track_id);
                    cv::putText(canvas, caption, cv::Point(box.x, std::max(14, box.y - 4)),
                                cv::FONT_HERSHEY_SIMPLEX, 0.5, colour, 2);
                }
            }

            std::ostringstream hud;
            hud << "Frame " << result.frame_id << " | Tracks: "
                << (result.tracks != nullptr ? result.tracks->size() : 0U);
            if (result.dt > 0.0f)
                hud << " | " << std::fixed << std::setprecision(1) << (1.0f / result.dt) << " FPS";
            cv::putText(canvas, hud.str(), cv::Point(12, 26), cv::FONT_HERSHEY_SIMPLEX, 0.7,
                        cv::Scalar(0, 255, 0), 2);
            return canvas;
        }
    } // namespace

    OpenCvDisplaySink::OpenCvDisplaySink(std::string window_title)
        : title_(std::move(window_title))
    {

    }

    bool OpenCvDisplaySink::on_frame(const FrameResult& result)
    {
        if (result.frame.data == nullptr || result.frame.width <= 0 || result.frame.height <= 0)
            return true;
        const cv::Mat canvas = draw_result(result);
        cv::imshow(title_, canvas);
        const int key = cv::waitKey(1) & 0xFF;
        return key != 27 && key != 'q' && key != 'Q';
    }

    void OpenCvDisplaySink::finish()
    {
        cv::destroyAllWindows();
    }

} // namespace SushiTrack::Inference
