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

#include <cmath>
#include <stdexcept>
#include <string>

#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Deterministic per-track BGR colour derived from track_id. */
        cv::Scalar writer_track_colour(int track_id)
        {
            const int r = (37 * track_id + 17) % 200 + 55;
            const int g = (67 * track_id + 89) % 200 + 55;
            const int b = (97 * track_id + 43) % 200 + 55;
            return cv::Scalar(b, g, r);
        }
    } // namespace

    /** @brief Holds the OpenCV VideoWriter instance. */
    struct OpenCvVideoWriterSink::Impl
    {
        cv::VideoWriter writer;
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
                const cv::Scalar colour = writer_track_colour(t.track_id);
                const cv::Rect box(static_cast<int>(std::lround(t.x)),
                                   static_cast<int>(std::lround(t.y)),
                                   static_cast<int>(std::lround(t.w)),
                                   static_cast<int>(std::lround(t.h)));
                cv::rectangle(canvas, box, colour, 2);
                cv::putText(canvas, "ID " + std::to_string(t.track_id),
                            cv::Point(box.x, std::max(14, box.y - 4)), cv::FONT_HERSHEY_SIMPLEX,
                            0.5, colour, 2);
            }
        }

        impl_->writer.write(canvas);
        return true;
    }

    void OpenCvVideoWriterSink::finish()
    {
        if (impl_->writer.isOpened())
            impl_->writer.release();
    }

} // namespace SushiTrack::Inference
