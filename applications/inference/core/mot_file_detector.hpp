/**************************************************************************/
/* mot_file_detector.hpp                                                  */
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
 * @file mot_file_detector.hpp
 * @brief Declares MotFileDetector, replaying detections from a MOTChallenge det.txt file.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include <core/detector.hpp>

namespace SushiTrack::Inference
{
    /** @brief Replays precomputed MOTChallenge `det.txt` detections indexed by 1-based frame_id. */
    class MotFileDetector final : public Detector
    {
        public:
            /**
             * @brief Loads detections from @p det_file_path and applies optional @p filter.
             * @throws std::runtime_error When @p det_file_path cannot be opened.
             */
            explicit MotFileDetector(const std::filesystem::path& det_file_path,
                                     DetectionFilter filter = {});

            /** @brief Returns "mot-file". */
            [[nodiscard]] std::string name() const override { return "mot-file"; }

            /** @brief Copies detections for @p frame_id into @p out (empty when absent). */
            void detect(int frame_id, const FrameView& frame,
                        std::vector<TrackerBridge::MOTDetection>& out) override;

        private:
            std::map<int, std::vector<TrackerBridge::MOTDetection>> frames_; /**< Per-frame dets. */
            DetectionFilter filter_;                                         /**< Class filter. */
    };

} // namespace SushiTrack::Inference
