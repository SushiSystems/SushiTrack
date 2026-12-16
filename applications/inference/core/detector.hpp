/**************************************************************************/
/* detector.hpp                                                           */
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
 * @file detector.hpp
 * @brief Declares DetectionFilter and the Detector interface.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <mot_detection.hpp>
#include <core/frame_view.hpp>

namespace SushiTrack::Inference
{
    /** @brief Optional class-ID allow-list; an empty list accepts every class. */
    struct DetectionFilter
    {
        std::vector<int> allowed_classes; /**< Empty accepts all classes. */

        /** @brief Returns true when @p label is allowed by this filter. */
        [[nodiscard]] bool accepts(int label) const noexcept
        {
            if (allowed_classes.empty())
                return true;
            return std::find(allowed_classes.begin(), allowed_classes.end(), label) !=
                   allowed_classes.end();
        }
    };

    /**
     * @brief Detects objects in one frame as top-left `(x, y, w, h)` boxes in source pixels with
     *        finite scores in `[0, 1]`.
     */
    class Detector
    {
        public:
            /** @brief Releases detector resources. */
            virtual ~Detector() = default;

            /** @brief Returns a human-readable detector name. */
            [[nodiscard]] virtual std::string name() const = 0;

            /** @brief Populates @p out with detections for @p frame (clearing previous entries). */
            virtual void detect(int frame_id, const FrameView& frame,
                                std::vector<TrackerBridge::MOTDetection>& out) = 0;
    };

} // namespace SushiTrack::Inference
