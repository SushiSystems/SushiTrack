/**************************************************************************/
/* mot_file_detector.cpp                                                  */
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
 * @file mot_file_detector.cpp
 * @brief Implements MotFileDetector.
 * @author Mustafa Garip
 */

#include <core/mot_file_detector.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace SushiTrack::Inference
{
    MotFileDetector::MotFileDetector(const std::filesystem::path& det_file_path,
                                     DetectionFilter filter)
        : filter_(std::move(filter))
    {
        std::ifstream input(det_file_path);
        if (!input.is_open())
            throw std::runtime_error("cannot open detection file: " + det_file_path.string());

        std::string line;
        while (std::getline(input, line))
        {
            if (line.empty() || line[0] == '#')
                continue;

            std::stringstream ss(line);
            std::string token;
            std::vector<float> values;
            while (std::getline(ss, token, ','))
            {
                try
                {
                    values.push_back(std::stof(token));
                }
                catch (...)
                {
                    values.clear();
                    break;
                }
            }
            if (values.size() < 7)
                continue;

            const int frame_id = static_cast<int>(values[0]);
            const float x = values[2];
            const float y = values[3];
            const float w = values[4];
            const float h = values[5];
            const float score = values[6];
            const int label = values.size() >= 8 ? static_cast<int>(values[7]) : 1;

            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || !std::isfinite(h) ||
                !std::isfinite(score) || w <= 0.0f || h <= 0.0f)
                continue;
            if (!filter_.accepts(label))
                continue;

            TrackerBridge::MOTDetection det;
            det.x = x;
            det.y = y;
            det.w = w;
            det.h = h;
            det.score = std::clamp(score, 0.0f, 1.0f);
            det.label = label;
            frames_[frame_id].push_back(std::move(det));
        }
    }

    void MotFileDetector::detect(int frame_id, const FrameView& /*frame*/,
                                 std::vector<TrackerBridge::MOTDetection>& out)
    {
        out.clear();
        const auto it = frames_.find(frame_id);
        if (it != frames_.end())
            out = it->second;
    }

} // namespace SushiTrack::Inference
