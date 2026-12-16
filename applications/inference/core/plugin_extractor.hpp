/**************************************************************************/
/* plugin_extractor.hpp                                                   */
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
 * @file plugin_extractor.hpp
 * @brief Declares PluginFeatureExtractor loading a dynamic `sushitrack_reid_plugin_v1` library.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <shared_library.hpp>
#include <core/feature_extractor.hpp>
#include <core/plugin_abi_v1.h>

namespace SushiTrack::Inference
{
    /** @brief Adapts a dynamic `sushitrack_reid_plugin_v1` shared library to FeatureExtractor. */
    class PluginFeatureExtractor final : public FeatureExtractor
    {
        public:
            /** @brief Loads @p plugin_path, validates ABI v1 and creates the plugin handle. */
            explicit PluginFeatureExtractor(const std::filesystem::path& plugin_path,
                                            const std::string& config_json = {});

            /** @brief Destroys the plugin extractor handle. */
            ~PluginFeatureExtractor() override;

            /** @brief Returns the extractor name reported by the plugin. */
            [[nodiscard]] std::string name() const override { return name_; }

            /** @brief Populates `det.feature` for each detection via the plugin. */
            void extract(const FrameView& frame,
                         std::vector<TrackerBridge::MOTDetection>& detections) override;

        private:
            std::shared_ptr<TrackerBridge::SharedLibrary> library_; /**< Loaded module. */
            const sushitrack_reid_plugin_v1_t* table_ = nullptr;    /**< Validated vtable. */
            void* handle_ = nullptr;                                /**< Opaque plugin handle. */
            std::string name_;                                      /**< Plugin name. */
            std::vector<float> feature_buffer_;                     /**< Reusable flat buffer. */
    };

} // namespace SushiTrack::Inference
