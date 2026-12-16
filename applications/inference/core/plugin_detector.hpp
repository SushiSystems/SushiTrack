/**************************************************************************/
/* plugin_detector.hpp                                                    */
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
 * @file plugin_detector.hpp
 * @brief Declares PluginDetector loading a dynamic `sushitrack_detector_plugin_v1` library.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <shared_library.hpp>
#include <core/detector.hpp>
#include <core/plugin_abi_v1.h>

namespace SushiTrack::Inference
{
    /** @brief Adapts a dynamic `sushitrack_detector_plugin_v1` shared library to Detector. */
    class PluginDetector final : public Detector
    {
        public:
            /** @brief Loads @p plugin_path, validates ABI v1 and creates the plugin handle. */
            explicit PluginDetector(const std::filesystem::path& plugin_path,
                                    const std::string& config_json = {},
                                    DetectionFilter filter = {});

            /** @brief Destroys the plugin detector handle. */
            ~PluginDetector() override;

            /** @brief Returns the detector name reported by the plugin. */
            [[nodiscard]] std::string name() const override { return name_; }

            /** @brief Runs the plugin detector on @p frame and applies DetectionFilter. */
            void detect(int frame_id, const FrameView& frame,
                        std::vector<TrackerBridge::MOTDetection>& out) override;

        private:
            std::shared_ptr<TrackerBridge::SharedLibrary> library_; /**< Loaded module. */
            const sushitrack_detector_plugin_v1_t* table_ = nullptr; /**< Validated vtable. */
            void* handle_ = nullptr;                                /**< Opaque plugin handle. */
            std::string name_;                                      /**< Plugin name. */
            DetectionFilter filter_;                                /**< Optional class filter. */
            std::vector<CDetection> buffer_;                        /**< Reusable C det buffer. */
    };

} // namespace SushiTrack::Inference
