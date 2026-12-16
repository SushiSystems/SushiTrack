/**************************************************************************/
/* plugin_detector.cpp                                                    */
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
 * @file plugin_detector.cpp
 * @brief Implements PluginDetector.
 * @author Mustafa Garip
 */

#include <core/plugin_detector.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Initial capacity for plugin detections; grows on demand. */
        constexpr std::size_t K_INITIAL_DET_CAPACITY = 512;

        /** @brief Reads the plugin's last_error() diagnostic when available. */
        std::string detector_plugin_error(const sushitrack_detector_plugin_v1_t* table)
        {
            if (table != nullptr && table->last_error != nullptr)
            {
                const char* msg = table->last_error();
                if (msg != nullptr && msg[0] != '\0')
                    return msg;
            }
            return "detector plugin call failed";
        }
    } // namespace

    PluginDetector::PluginDetector(const std::filesystem::path& plugin_path,
                                   const std::string& config_json, DetectionFilter filter)
        : filter_(std::move(filter)), buffer_(K_INITIAL_DET_CAPACITY)
    {
        library_ = std::make_shared<TrackerBridge::SharedLibrary>(plugin_path);
        auto fn = reinterpret_cast<sushitrack_detector_plugin_fn>(
            library_->symbol(SUSHITRACK_DETECTOR_PLUGIN_SYMBOL));
        table_ = fn();
        if (table_ == nullptr)
        {
            throw std::runtime_error("detector plugin '" + plugin_path.string() +
                                     "' returned a null descriptor table");
        }
        if (table_->abi_version != SUSHITRACK_INFER_PLUGIN_ABI_V1)
        {
            throw std::runtime_error(
                "detector plugin '" + plugin_path.string() + "' has ABI version " +
                std::to_string(table_->abi_version) + "; expected " +
                std::to_string(SUSHITRACK_INFER_PLUGIN_ABI_V1));
        }
        if (table_->name == nullptr || table_->create == nullptr || table_->detect == nullptr ||
            table_->destroy == nullptr)
        {
            throw std::runtime_error("detector plugin '" + plugin_path.string() +
                                     "' is missing required vtable entry points");
        }
        const char* plugin_name = table_->name();
        if (plugin_name == nullptr || plugin_name[0] == '\0')
            throw std::runtime_error("detector plugin reported an empty name");
        name_ = plugin_name;
        handle_ = table_->create(config_json.empty() ? nullptr : config_json.c_str());
        if (handle_ == nullptr)
        {
            throw std::runtime_error("detector plugin '" + name_ + "' create() failed: " +
                                     detector_plugin_error(table_));
        }
    }

    PluginDetector::~PluginDetector()
    {
        if (handle_ != nullptr && table_ != nullptr && table_->destroy != nullptr)
            table_->destroy(handle_);
    }

    void PluginDetector::detect(int /*frame_id*/, const FrameView& frame,
                                std::vector<TrackerBridge::MOTDetection>& out)
    {
        out.clear();
        const sushitrack_plugin_frame_t c_frame{
            frame.data,
            frame.width,
            frame.height,
            frame.channels,
            frame.effective_stride(),
            frame.format == PixelFormat::Bgr8 ? 1 : 0,
        };

        std::size_t count = 0;
        int rc = table_->detect(handle_, &c_frame, buffer_.data(), buffer_.size(), &count);
        if (rc == TRACKER_BRIDGE_TRUNCATED && count > buffer_.size())
        {
            buffer_.resize(count);
            rc = table_->detect(handle_, &c_frame, buffer_.data(), buffer_.size(), &count);
        }
        if (rc != TRACKER_BRIDGE_OK && rc != TRACKER_BRIDGE_TRUNCATED)
        {
            throw std::runtime_error("detector plugin '" + name_ + "' detect() failed: " +
                                     detector_plugin_error(table_));
        }

        const std::size_t written = std::min(count, buffer_.size());
        out.reserve(written);
        for (std::size_t i = 0; i < written; ++i)
        {
            const CDetection& d = buffer_[i];
            if (!std::isfinite(d.x) || !std::isfinite(d.y) || !std::isfinite(d.w) ||
                !std::isfinite(d.h) || !std::isfinite(d.score) || d.w <= 0.0f || d.h <= 0.0f)
                continue;
            if (!filter_.accepts(d.label))
                continue;

            TrackerBridge::MOTDetection det{d.x, d.y, d.w, d.h, std::clamp(d.score, 0.0f, 1.0f),
                                            d.label, {}};
            if (d.feat != nullptr && d.feat_dim > 0)
                det.feature.assign(d.feat, d.feat + d.feat_dim);
            out.push_back(std::move(det));
        }
    }

} // namespace SushiTrack::Inference
