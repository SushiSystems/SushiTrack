/**************************************************************************/
/* sushiai_detector.hpp                                                   */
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
 * @file sushiai_detector.hpp
 * @brief Declares SushiAIDetector, the stock Detector backed by SushiAI::vision_c.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <SushiAI/c_api/vision_c.h>

#include <core/detector.hpp>
#include <sushiai/sushiai_runtime_handle.hpp>

namespace SushiTrack::Inference
{
    /** @brief Stock object detector running `.json` + `.sushi` models via SushiAI::vision_c. */
    class SushiAIDetector final : public Detector
    {
        public:
            /**
             * @brief Loads and compiles a SushiAI detection model on @p runtime.
             * @param runtime Must outlive this detector.
             * @throws std::runtime_error When model loading or compilation fails.
             */
            SushiAIDetector(const SushiAIRuntimeHandle& runtime,
                            const std::filesystem::path& model_json_path,
                            const std::filesystem::path& weights_sushi_path,
                            const sushiai_detector_options_t& options,
                            DetectionFilter filter = {});

            /** @brief Deleted: detector handles are not copied. */
            SushiAIDetector(const SushiAIDetector&) = delete;

            /** @brief Deleted: detector handles are not copied. */
            SushiAIDetector& operator=(const SushiAIDetector&) = delete;

            /** @brief Destroys the underlying SushiAI detector handle. */
            ~SushiAIDetector() override;

            /** @brief Returns "sushiai". */
            [[nodiscard]] std::string name() const override { return "sushiai"; }

            /** @brief Runs SushiAI detection and converts boxes to `(x, y, w, h)` with filter. */
            void detect(int frame_id, const FrameView& frame,
                        std::vector<TrackerBridge::MOTDetection>& out) override;

        private:
            sushiai_detector_t detector_ = nullptr;   /**< Owned C detector handle. */
            DetectionFilter filter_;                  /**< Optional class-ID allow-list. */
            std::vector<sushiai_detection_t> buffer_; /**< Reusable output buffer. */
    };

} // namespace SushiTrack::Inference
