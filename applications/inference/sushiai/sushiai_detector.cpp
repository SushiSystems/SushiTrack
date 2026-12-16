/**************************************************************************/
/* sushiai_detector.cpp                                                   */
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
 * @file sushiai_detector.cpp
 * @brief Implements SushiAIDetector.
 * @author Mustafa Garip
 */

#include <sushiai/sushiai_detector.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Initial detection output capacity; resized automatically on overflow. */
        constexpr std::size_t K_INITIAL_CAPACITY = 300;
    } // namespace

    SushiAIDetector::SushiAIDetector(const SushiAIRuntimeHandle& runtime,
                                     const std::filesystem::path& model_json_path,
                                     const std::filesystem::path& weights_sushi_path,
                                     const sushiai_detector_options_t& options,
                                     DetectionFilter filter)
        : filter_(std::move(filter)), buffer_(K_INITIAL_CAPACITY)
    {
        const std::string model_str = model_json_path.string();
        const std::string weights_str = weights_sushi_path.string();
        const sushiai_vision_status_t status = sushiai_detector_create(
            runtime.handle(), model_str.c_str(), weights_str.c_str(), &options, &detector_);
        if (status != SUSHIAI_VISION_OK || detector_ == nullptr)
        {
            const char* detail = sushiai_vision_last_error();
            throw std::runtime_error(
                "failed to create SushiAI detector for '" + model_str + "': " +
                std::string(detail != nullptr && detail[0] != '\0' ? detail : "unknown error"));
        }
    }

    SushiAIDetector::~SushiAIDetector()
    {
        if (detector_ != nullptr)
            sushiai_detector_destroy(detector_);
    }

    void SushiAIDetector::detect(int /*frame_id*/, const FrameView& frame,
                                 std::vector<TrackerBridge::MOTDetection>& out)
    {
        out.clear();
        const sushiai_frame_view_t c_frame{
            frame.data,
            frame.width,
            frame.height,
            frame.channels,
            frame.effective_stride(),
            frame.format == PixelFormat::Bgr8 ? SUSHIAI_PIXEL_BGR8 : SUSHIAI_PIXEL_RGB8,
        };

        std::size_t count = 0;
        sushiai_vision_status_t status =
            sushiai_detector_detect(detector_, &c_frame, buffer_.data(), buffer_.size(), &count);
        if (status == SUSHIAI_VISION_BUFFER_TOO_SMALL && count > buffer_.size())
        {
            buffer_.resize(count);
            status = sushiai_detector_detect(detector_, &c_frame, buffer_.data(), buffer_.size(),
                                             &count);
        }
        if (status != SUSHIAI_VISION_OK)
        {
            const char* detail = sushiai_vision_last_error();
            throw std::runtime_error(
                "SushiAI detection failed: " +
                std::string(detail != nullptr && detail[0] != '\0' ? detail : "unknown error"));
        }

        const std::size_t written = std::min(count, buffer_.size());
        out.reserve(written);
        for (std::size_t i = 0; i < written; ++i)
        {
            const sushiai_detection_t& d = buffer_[i];
            const float w = d.x2 - d.x1;
            const float h = d.y2 - d.y1;
            if (w <= 0.0f || h <= 0.0f)
                continue;
            if (!filter_.accepts(d.class_id))
                continue;

            TrackerBridge::MOTDetection det;
            det.x = d.x1;
            det.y = d.y1;
            det.w = w;
            det.h = h;
            det.score = d.score;
            det.label = d.class_id;
            out.push_back(std::move(det));
        }
    }

} // namespace SushiTrack::Inference
