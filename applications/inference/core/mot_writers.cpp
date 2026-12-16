/**************************************************************************/
/* mot_writers.cpp                                                        */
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
 * @file mot_writers.cpp
 * @brief Implements MotDetectionWriterSink and MotPredictionWriterSink.
 * @author Mustafa Garip
 */

#include <core/mot_writers.hpp>

#include <iomanip>
#include <stdexcept>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Opens @p path for writing after creating any missing parent directories. */
        std::ofstream open_writer(const std::filesystem::path& path)
        {
            if (path.has_parent_path())
                std::filesystem::create_directories(path.parent_path());
            std::ofstream stream(path);
            if (!stream.is_open())
                throw std::runtime_error("cannot open output file: " + path.string());
            stream << std::fixed << std::setprecision(4);
            return stream;
        }
    } // namespace

    MotDetectionWriterSink::MotDetectionWriterSink(const std::filesystem::path& path)
        : out_(open_writer(path))
    {

    }

    bool MotDetectionWriterSink::on_frame(const FrameResult& result)
    {
        if (result.detections == nullptr)
            return true;
        for (const TrackerBridge::MOTDetection& d : *result.detections)
        {
            out_ << result.frame_id << ",-1," << d.x << "," << d.y << "," << d.w << "," << d.h
                 << "," << d.score << "," << d.label << ",-1,-1\n";
        }
        return out_.good();
    }

    void MotDetectionWriterSink::finish()
    {
        out_.flush();
    }

    MotPredictionWriterSink::MotPredictionWriterSink(const std::filesystem::path& path)
        : out_(open_writer(path))
    {

    }

    bool MotPredictionWriterSink::on_frame(const FrameResult& result)
    {
        if (result.tracks == nullptr)
            return true;
        for (const TrackerBridge::TrackResult& t : *result.tracks)
        {
            out_ << result.frame_id << "," << t.track_id << "," << t.x << "," << t.y << "," << t.w
                 << "," << t.h << "," << t.score << ",-1,-1,-1\n";
        }
        return out_.good();
    }

    void MotPredictionWriterSink::finish()
    {
        out_.flush();
    }

} // namespace SushiTrack::Inference
