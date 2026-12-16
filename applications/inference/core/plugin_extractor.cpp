/**************************************************************************/
/* plugin_extractor.cpp                                                   */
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
 * @file plugin_extractor.cpp
 * @brief Implements PluginFeatureExtractor.
 * @author Mustafa Garip
 */

#include <core/plugin_extractor.hpp>

#include <cstddef>
#include <stdexcept>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Initial per-detection embedding width estimate before first resize. */
        constexpr std::size_t K_DEFAULT_FEAT_DIM = 512;

        /** @brief Reads the plugin's last_error() diagnostic when available. */
        std::string reid_plugin_error(const sushitrack_reid_plugin_v1_t* table)
        {
            if (table != nullptr && table->last_error != nullptr)
            {
                const char* msg = table->last_error();
                if (msg != nullptr && msg[0] != '\0')
                    return msg;
            }
            return "ReID plugin call failed";
        }
    } // namespace

    PluginFeatureExtractor::PluginFeatureExtractor(const std::filesystem::path& plugin_path,
                                                   const std::string& config_json)
    {
        library_ = std::make_shared<TrackerBridge::SharedLibrary>(plugin_path);
        auto fn = reinterpret_cast<sushitrack_reid_plugin_fn>(
            library_->symbol(SUSHITRACK_REID_PLUGIN_SYMBOL));
        table_ = fn();
        if (table_ == nullptr)
        {
            throw std::runtime_error("ReID plugin '" + plugin_path.string() +
                                     "' returned a null descriptor table");
        }
        if (table_->abi_version != SUSHITRACK_INFER_PLUGIN_ABI_V1)
        {
            throw std::runtime_error(
                "ReID plugin '" + plugin_path.string() + "' has ABI version " +
                std::to_string(table_->abi_version) + "; expected " +
                std::to_string(SUSHITRACK_INFER_PLUGIN_ABI_V1));
        }
        if (table_->name == nullptr || table_->create == nullptr || table_->extract == nullptr ||
            table_->destroy == nullptr)
        {
            throw std::runtime_error("ReID plugin '" + plugin_path.string() +
                                     "' is missing required vtable entry points");
        }
        const char* plugin_name = table_->name();
        if (plugin_name == nullptr || plugin_name[0] == '\0')
            throw std::runtime_error("ReID plugin reported an empty name");
        name_ = plugin_name;
        handle_ = table_->create(config_json.empty() ? nullptr : config_json.c_str());
        if (handle_ == nullptr)
        {
            throw std::runtime_error("ReID plugin '" + name_ + "' create() failed: " +
                                     reid_plugin_error(table_));
        }
    }

    PluginFeatureExtractor::~PluginFeatureExtractor()
    {
        if (handle_ != nullptr && table_ != nullptr && table_->destroy != nullptr)
            table_->destroy(handle_);
    }

    void PluginFeatureExtractor::extract(const FrameView& frame,
                                         std::vector<TrackerBridge::MOTDetection>& detections)
    {
        if (detections.empty())
            return;

        std::vector<CDetection> c_dets;
        c_dets.reserve(detections.size());
        for (const TrackerBridge::MOTDetection& d : detections)
            c_dets.push_back(CDetection{d.x, d.y, d.w, d.h, d.score, d.label, nullptr, 0});

        const sushitrack_plugin_frame_t c_frame{
            frame.data,
            frame.width,
            frame.height,
            frame.channels,
            frame.effective_stride(),
            frame.format == PixelFormat::Bgr8 ? 1 : 0,
        };

        const std::size_t min_floats = detections.size() * K_DEFAULT_FEAT_DIM;
        if (feature_buffer_.size() < min_floats)
            feature_buffer_.resize(min_floats);

        std::size_t dim = 0;
        int rc = table_->extract(handle_, &c_frame, c_dets.data(), c_dets.size(),
                                 feature_buffer_.data(), feature_buffer_.size(), &dim);
        if (rc == TRACKER_BRIDGE_TRUNCATED && dim > 0)
        {
            feature_buffer_.resize(detections.size() * dim);
            rc = table_->extract(handle_, &c_frame, c_dets.data(), c_dets.size(),
                                 feature_buffer_.data(), feature_buffer_.size(), &dim);
        }
        if (rc != TRACKER_BRIDGE_OK)
        {
            throw std::runtime_error("ReID plugin '" + name_ + "' extract() failed: " +
                                     reid_plugin_error(table_));
        }
        if (dim == 0 || feature_buffer_.size() < detections.size() * dim)
            return;

        for (std::size_t i = 0; i < detections.size(); ++i)
        {
            const float* row = feature_buffer_.data() + i * dim;
            detections[i].feature.assign(row, row + dim);
        }
    }

} // namespace SushiTrack::Inference
