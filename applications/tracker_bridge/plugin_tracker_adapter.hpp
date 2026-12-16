/**************************************************************************/
/* plugin_tracker_adapter.hpp                                             */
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
 * @file plugin_tracker_adapter.hpp
 * @brief Declares PluginTrackerAdapter and TrackerRegistry plugin registration.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <shared_library.hpp>
#include <tracker_adapter.hpp>
#include <tracker_plugin_v1.h>
#include <tracker_registry.hpp>

namespace TrackerBridge
{
    /** @brief Drives a dynamically loaded `sushitrack_tracker_plugin_v1` shared library. */
    class PluginTrackerAdapter final : public TrackerAdapter
    {
        public:
            /**
             * @brief Creates one tracker instance from an already loaded plugin library and table.
             * @throws std::runtime_error When the table is invalid or plugin creation fails.
             */
            PluginTrackerAdapter(std::shared_ptr<SharedLibrary> library,
                                 const sushitrack_tracker_plugin_v1_t* table,
                                 const std::string& config_json = {});

            /** @brief Loads @p plugin_path, validates ABI v1 and creates a tracker instance. */
            explicit PluginTrackerAdapter(const std::filesystem::path& plugin_path,
                                          const std::string& config_json = {});

            /** @brief Destroys the plugin tracker instance. */
            ~PluginTrackerAdapter() override;

            /** @brief Returns the tracker name reported by the plugin. */
            [[nodiscard]] std::string name() const override;

            /** @brief Runs one frame through the plugin update entry point. */
            [[nodiscard]] std::vector<TrackResult> update(const std::vector<MOTDetection>& dets,
                                                          float dt = 1.0f) override;

            /** @brief Forwards frame rate configuration to the plugin. */
            void set_frame_rate(int fps) override;

        private:
            std::shared_ptr<SharedLibrary> library_;     /**< Keeps the plugin module mapped. */
            const sushitrack_tracker_plugin_v1_t* table_; /**< Validated plugin vtable. */
            void* handle_ = nullptr;                     /**< Opaque plugin tracker handle. */
            std::string name_;                           /**< Cached plugin tracker name. */
            std::vector<CTrackResult> out_buffer_;       /**< Reusable output buffer. */
    };

    /**
     * @brief Loads a tracker plugin library, verifies ABI v1, registers its creator into
     *        @p registry and returns the registered tracker name.
     * @throws std::runtime_error When loading, symbol lookup or ABI validation fails.
     */
    [[nodiscard]] std::string register_tracker_plugin(TrackerRegistry& registry,
                                                      const std::filesystem::path& plugin_path,
                                                      const std::string& config_json = {});

} // namespace TrackerBridge
