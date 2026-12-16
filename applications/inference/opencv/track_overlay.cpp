/**************************************************************************/
/* track_overlay.cpp                                                      */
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
 * @file track_overlay.cpp
 * @brief Implements TrackOverlay.
 * @author Mustafa Garip
 */

#include <opencv/track_overlay.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Track colours in BGR, chosen to stay apart from each other on video. */
        const std::array<cv::Scalar, 12> K_PALETTE{{
            {246, 130, 59}, {94, 197, 34},  {22, 115, 249}, {247, 85, 168},
            {212, 182, 6},  {68, 68, 239},  {8, 179, 234},  {153, 72, 236},
            {166, 184, 20}, {241, 102, 99}, {22, 204, 132}, {94, 63, 244},
        }};

        /** @brief Number of foot points a trail keeps. */
        constexpr std::size_t K_TRAIL_POINTS = 32;
        /** @brief Frames a trail survives without its track. */
        constexpr int K_TRAIL_TIMEOUT_FRAMES = 30;
        constexpr int K_FONT = cv::FONT_HERSHEY_DUPLEX;

        cv::Scalar colour_of(int track_id)
        {
            return K_PALETTE[static_cast<std::size_t>(std::abs(track_id)) % K_PALETTE.size()];
        }

        /** @brief Returns black or white, whichever reads better on @p background. */
        cv::Scalar text_colour_on(const cv::Scalar& background)
        {
            const double luma =
                0.114 * background[0] + 0.587 * background[1] + 0.299 * background[2];
            return luma > 150.0 ? cv::Scalar(20, 20, 20) : cv::Scalar(255, 255, 255);
        }

        /** @brief Returns @p track's box in whole pixels. */
        cv::Rect box_of(const TrackerBridge::TrackResult& track)
        {
            return cv::Rect(static_cast<int>(std::lround(track.x)),
                            static_cast<int>(std::lround(track.y)),
                            static_cast<int>(std::lround(track.w)),
                            static_cast<int>(std::lround(track.h)));
        }

        /** @brief Blends @p colour over the part of @p area that lies inside @p canvas. */
        void shade(cv::Mat& canvas, const cv::Rect& area, const cv::Scalar& colour, double alpha)
        {
            const cv::Rect visible = area & cv::Rect(0, 0, canvas.cols, canvas.rows);
            if (visible.empty())
                return;
            cv::Mat region = canvas(visible);
            const cv::Mat tint(region.size(), region.type(), colour);
            cv::addWeighted(tint, alpha, region, 1.0 - alpha, 0.0, region);
        }

        /** @brief Draws the box of @p track with its id on a filled label. */
        void draw_track(cv::Mat& canvas, const TrackerBridge::TrackResult& track, double scale)
        {
            const cv::Scalar colour = colour_of(track.track_id);
            const cv::Rect box = box_of(track);
            const int line = std::max(1, static_cast<int>(std::lround(2.0 * scale)));
            shade(canvas, box, colour, 0.10);
            cv::rectangle(canvas, box, colour, line, cv::LINE_AA);

            const std::string text = std::to_string(track.track_id);
            const double font_scale = 0.55 * scale;
            int baseline = 0;
            const cv::Size size = cv::getTextSize(text, K_FONT, font_scale, 1, &baseline);
            const int pad = std::max(2, static_cast<int>(std::lround(5.0 * scale)));
            const int height = size.height + 2 * pad;
            const int top = box.y >= height ? box.y - height : box.y;
            const cv::Rect label(box.x - line / 2, top, size.width + 2 * pad, height);
            shade(canvas, label, colour, 0.92);
            cv::putText(canvas, text, cv::Point(label.x + pad, label.y + pad + size.height),
                        K_FONT, font_scale, text_colour_on(colour), 1, cv::LINE_AA);
        }

        /** @brief Draws @p points as a line that thickens towards the newest point. */
        template <typename Points>
        void draw_trail(cv::Mat& canvas, const Points& points, const cv::Scalar& colour,
                        double scale)
        {
            for (std::size_t i = 1; i < points.size(); ++i)
            {
                const double age = static_cast<double>(i) / static_cast<double>(points.size());
                const int line = std::max(1, static_cast<int>(std::lround(4.0 * scale * age)));
                cv::line(canvas, cv::Point(points[i - 1].x, points[i - 1].y),
                         cv::Point(points[i].x, points[i].y), colour, line, cv::LINE_AA);
            }
        }

        /** @brief Draws the frame rate, track count and frame number in the top left corner. */
        void draw_panel(cv::Mat& canvas, const FrameResult& result, double scale)
        {
            const auto px = [scale](int value) { return static_cast<int>(std::lround(value * scale)); };
            const cv::Rect panel(px(20), px(20), px(290), px(118));
            shade(canvas, panel, cv::Scalar(18, 16, 14), 0.68);
            cv::rectangle(canvas, cv::Rect(panel.x, panel.y, px(5), panel.height), K_PALETTE[0],
                          cv::FILLED);

            char rate[16] = "--";
            if (result.frames_per_second > 0.0)
                std::snprintf(rate, sizeof rate, "%.1f", result.frames_per_second);
            int baseline = 0;
            const cv::Size size = cv::getTextSize(rate, K_FONT, 1.9 * scale, 2, &baseline);
            const cv::Point origin(panel.x + px(24), panel.y + px(68));
            cv::putText(canvas, rate, origin, K_FONT, 1.9 * scale, cv::Scalar(255, 255, 255),
                        std::max(1, px(2)), cv::LINE_AA);
            cv::putText(canvas, "FPS", cv::Point(origin.x + size.width + px(12), origin.y), K_FONT,
                        0.7 * scale, cv::Scalar(175, 170, 165), 1, cv::LINE_AA);

            const std::size_t count = result.tracks != nullptr ? result.tracks->size() : 0U;
            const std::string detail = std::to_string(count) +
                                       (count == 1 ? " track" : " tracks") + "   frame " +
                                       std::to_string(result.frame_id);
            cv::putText(canvas, detail, cv::Point(origin.x, panel.y + px(100)), K_FONT,
                        0.6 * scale, cv::Scalar(205, 200, 195), 1, cv::LINE_AA);
        }

        /** @brief Returns a writable BGR copy of @p view. */
        cv::Mat to_bgr(const FrameView& view)
        {
            const int type = view.channels == 1 ? CV_8UC1 : CV_8UC3;
            const cv::Mat wrapped(view.height, view.width, type,
                                  const_cast<std::uint8_t*>(view.data), view.effective_stride());
            cv::Mat canvas;
            if (view.channels == 3 && view.format == PixelFormat::Rgb8)
                cv::cvtColor(wrapped, canvas, cv::COLOR_RGB2BGR);
            else if (view.channels == 1)
                cv::cvtColor(wrapped, canvas, cv::COLOR_GRAY2BGR);
            else
                canvas = wrapped.clone();
            return canvas;
        }
    } // namespace

    cv::Mat TrackOverlay::render(const FrameResult& result)
    {
        cv::Mat canvas = to_bgr(result.frame);
        const double scale = std::max(0.5, canvas.rows / 1080.0);
        update_trails(result);
        for (const auto& [id, trail] : trails_)
        {
            if (trail.last_frame == result.frame_id)
                draw_trail(canvas, trail.points, colour_of(id), scale);
        }
        if (result.tracks != nullptr)
        {
            for (const TrackerBridge::TrackResult& track : *result.tracks)
                draw_track(canvas, track, scale);
        }
        draw_panel(canvas, result, scale);
        return canvas;
    }

    void TrackOverlay::update_trails(const FrameResult& result)
    {
        if (result.tracks != nullptr)
        {
            for (const TrackerBridge::TrackResult& track : *result.tracks)
            {
                const cv::Rect box = box_of(track);
                Trail& trail = trails_[track.track_id];
                trail.points.push_back(FootPoint{box.x + box.width / 2, box.y + box.height});
                if (trail.points.size() > K_TRAIL_POINTS)
                    trail.points.pop_front();
                trail.last_frame = result.frame_id;
            }
        }
        for (auto it = trails_.begin(); it != trails_.end();)
        {
            if (result.frame_id - it->second.last_frame > K_TRAIL_TIMEOUT_FRAMES)
                it = trails_.erase(it);
            else
                ++it;
        }
    }

} // namespace SushiTrack::Inference
