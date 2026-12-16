/**************************************************************************/
/* feature_extractor.hpp                                                  */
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
 * @file feature_extractor.hpp
 * @brief Declares the FeatureExtractor interface and NullFeatureExtractor.
 * @author Mustafa Garip
 */

#pragma once

#include <string>
#include <vector>

#include <mot_detection.hpp>
#include <core/frame_view.hpp>

namespace SushiTrack::Inference
{
    /** @brief Computes L2-normalised appearance embeddings in place for frame detections. */
    class FeatureExtractor
    {
        public:
            /** @brief Releases extractor resources. */
            virtual ~FeatureExtractor() = default;

            /** @brief Returns a human-readable extractor name. */
            [[nodiscard]] virtual std::string name() const = 0;

            /** @brief Populates `det.feature` for each entry in @p detections. */
            virtual void extract(const FrameView& frame,
                                 std::vector<TrackerBridge::MOTDetection>& detections) = 0;
    };

    /** @brief No-op extractor used when ReID is disabled. */
    class NullFeatureExtractor final : public FeatureExtractor
    {
        public:
            /** @brief Returns "none". */
            [[nodiscard]] std::string name() const override { return "none"; }

            /** @brief Leaves detections unchanged. */
            void extract(const FrameView& /*frame*/,
                         std::vector<TrackerBridge::MOTDetection>& /*detections*/) override
            {

            }
    };

} // namespace SushiTrack::Inference
