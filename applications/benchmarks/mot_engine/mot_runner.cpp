/**************************************************************************/
/* mot_runner.cpp                                                         */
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
 * @file mot_runner.cpp
 * @brief Defines run_mot_sequence.
 * @author Mustafa Garip
 */

#include <mot_runner.hpp>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <SushiTrack/logging/logger.hpp>

#include <frame_recorder.hpp>
#include <mot_engine_log_category.hpp>
#include <mot_sequence.hpp>

namespace MOTEngine
{
    std::string perf_line(const std::string& tracker, const std::string& sequence,
                          const RunResult& result)
    {
        if (result.frames_processed == 0)
            return {};
        std::ostringstream line;
        line << "[ PERF " << tracker << " ] " << sequence << ": " << result.mean_us()
             << " us/frame  (" << result.frames_processed << " frames)";
        return line.str();
    }

    RunResult run_mot_sequence(const std::filesystem::path& data_root, const std::string& sequence,
                               TrackerBridge::TrackerAdapter& adapter,
                               const std::filesystem::path& predictions,
                               const std::filesystem::path& profiles)
    {
        const std::filesystem::path base = data_root / sequence;
        const std::filesystem::path detections = base / "det" / "det.txt";
        if (!std::filesystem::exists(detections))
            throw std::runtime_error("det.txt not found: " + detections.string());

        const std::string seqinfo_path = (base / "seqinfo.ini").string();
        const int fps = read_frame_rate(seqinfo_path, 30);
        const float dt = 1.0f / static_cast<float>(fps);
        adapter.set_frame_rate(fps);

        const MOTFrames frames = read_mot_detections(detections.string());
        const int declared_length = read_seq_length(seqinfo_path);
        const int max_det_frame = frames.empty() ? 0 : frames.rbegin()->first;
        const int total_frames = std::max(declared_length, max_det_frame);
        if (total_frames <= 0)
        {
            SUSHITRACK_LOG_WARN(K_MOT_ENGINE_LOG_CATEGORY,
                                "{}: {} holds no detections; the sequence is skipped.", sequence,
                                detections.string());
            return {};
        }

        const std::filesystem::path folder =
            (predictions.empty() ? base / "pred" : predictions) / adapter.name();
        std::filesystem::create_directories(folder);
        const std::filesystem::path output = folder / (sequence + ".txt");
        std::ofstream out(output);
        if (!out.is_open())
            throw std::runtime_error("cannot write " + output.string());

        RunResult result;
        const std::vector<TrackerBridge::MOTDetection> empty_dets;
        FrameRecorder recorder(profiles, adapter.name(), sequence,
                               static_cast<std::size_t>(total_frames));
        std::vector<std::pair<int, std::vector<TrackerBridge::TrackResult>>> reported;
        reported.reserve(static_cast<std::size_t>(total_frames));
        for (int frame = 1; frame <= total_frames; ++frame)
        {
            const auto found = frames.find(frame);
            const std::vector<TrackerBridge::MOTDetection>& dets =
                found != frames.end() ? found->second : empty_dets;
            recorder.begin_frame();
            const auto start = std::chrono::steady_clock::now();
            std::vector<TrackerBridge::TrackResult> tracks = adapter.update(dets, dt);
            result.total_tracking_us +=
                std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
                    .count();
            reported.emplace_back(frame, std::move(tracks));
            ++result.frames_processed;
        }

        const FrameRecording recording = recorder.finish();
        result.profile = recording.path;
        result.profile_dropped = recording.dropped;

        for (const auto& [frame, tracks] : reported)
            write_mot_tracks(out, frame, tracks);
        return result;
    }

    void write_mot_tracks(std::ostream& out, int frame,
                          const std::vector<TrackerBridge::TrackResult>& tracks)
    {
        for (const TrackerBridge::TrackResult& t : tracks)
        {
            out << frame << "," << t.track_id << "," << t.x << "," << t.y << "," << t.w << ","
                << t.h << "," << t.score << ",-1,-1,-1\n";
        }
    }
} // namespace MOTEngine
