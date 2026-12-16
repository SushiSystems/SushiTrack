/**************************************************************************/
/* plugin_tracker_adapter.cpp                                             */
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
 * @file plugin_tracker_adapter.cpp
 * @brief Implements PluginTrackerAdapter and register_tracker_plugin.
 * @author Mustafa Garip
 */

#include <plugin_tracker_adapter.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace TrackerBridge
{
    namespace
    {
        /** @brief Initial track buffer capacity grown automatically if a plugin returns more. */
        constexpr std::size_t K_INITIAL_TRACK_CAPACITY = 1024;

        /** @brief Loads and validates the v1 descriptor table exported by @p library. */
        const sushitrack_tracker_plugin_v1_t* load_tracker_table(const SharedLibrary& library)
        {
            auto fn = reinterpret_cast<sushitrack_tracker_plugin_fn>(
                library.symbol(SUSHITRACK_TRACKER_PLUGIN_SYMBOL));
            const sushitrack_tracker_plugin_v1_t* table = fn();
            if (table == nullptr)
            {
                throw std::runtime_error("tracker plugin '" + library.path().string() +
                                         "' returned a null descriptor table");
            }
            if (table->abi_version != SUSHITRACK_TRACKER_PLUGIN_ABI_V1)
            {
                throw std::runtime_error(
                    "tracker plugin '" + library.path().string() + "' has ABI version " +
                    std::to_string(table->abi_version) + "; expected " +
                    std::to_string(SUSHITRACK_TRACKER_PLUGIN_ABI_V1));
            }
            if (table->name == nullptr || table->create == nullptr ||
                table->set_frame_rate == nullptr || table->update == nullptr ||
                table->destroy == nullptr)
            {
                throw std::runtime_error("tracker plugin '" + library.path().string() +
                                         "' is missing required vtable entry points");
            }
            return table;
        }

        /** @brief Reads the plugin's last_error() string when available. */
        std::string plugin_error(const sushitrack_tracker_plugin_v1_t* table)
        {
            if (table != nullptr && table->last_error != nullptr)
            {
                const char* msg = table->last_error();
                if (msg != nullptr && msg[0] != '\0')
                    return msg;
            }
            return "plugin call failed";
        }
    } // namespace

    PluginTrackerAdapter::PluginTrackerAdapter(std::shared_ptr<SharedLibrary> library,
                                               const sushitrack_tracker_plugin_v1_t* table,
                                               const std::string& config_json)
        : library_(std::move(library)), table_(table), out_buffer_(K_INITIAL_TRACK_CAPACITY)
    {
        if (library_ == nullptr || table_ == nullptr)
            throw std::runtime_error("PluginTrackerAdapter requires a valid library and table");
        const char* plugin_name = table_->name();
        if (plugin_name == nullptr || plugin_name[0] == '\0')
            throw std::runtime_error("tracker plugin reported an empty name");
        name_ = plugin_name;
        handle_ = table_->create(config_json.empty() ? nullptr : config_json.c_str());
        if (handle_ == nullptr)
        {
            throw std::runtime_error("tracker plugin '" + name_ + "' create() failed: " +
                                     plugin_error(table_));
        }
    }

    PluginTrackerAdapter::PluginTrackerAdapter(const std::filesystem::path& plugin_path,
                                               const std::string& config_json)
        : out_buffer_(K_INITIAL_TRACK_CAPACITY)
    {
        library_ = std::make_shared<SharedLibrary>(plugin_path);
        table_ = load_tracker_table(*library_);
        const char* plugin_name = table_->name();
        if (plugin_name == nullptr || plugin_name[0] == '\0')
            throw std::runtime_error("tracker plugin reported an empty name");
        name_ = plugin_name;
        handle_ = table_->create(config_json.empty() ? nullptr : config_json.c_str());
        if (handle_ == nullptr)
        {
            throw std::runtime_error("tracker plugin '" + name_ + "' create() failed: " +
                                     plugin_error(table_));
        }
    }

    PluginTrackerAdapter::~PluginTrackerAdapter()
    {
        if (handle_ != nullptr && table_ != nullptr && table_->destroy != nullptr)
            table_->destroy(handle_);
    }

    std::string PluginTrackerAdapter::name() const
    {
        return name_;
    }

    void PluginTrackerAdapter::set_frame_rate(int fps)
    {
        table_->set_frame_rate(handle_, fps);
    }

    std::vector<TrackResult> PluginTrackerAdapter::update(const std::vector<MOTDetection>& dets,
                                                          float dt)
    {
        std::vector<CDetection> c_dets;
        c_dets.reserve(dets.size());
        for (const MOTDetection& d : dets)
        {
            c_dets.push_back(CDetection{
                d.x,
                d.y,
                d.w,
                d.h,
                d.score,
                d.label,
                d.feature.empty() ? nullptr : d.feature.data(),
                static_cast<int>(d.feature.size()),
            });
        }

        std::size_t out_count = 0;
        int rc = table_->update(handle_, c_dets.empty() ? nullptr : c_dets.data(), c_dets.size(),
                                dt, out_buffer_.data(), out_buffer_.size(), &out_count);
        if (rc == TRACKER_BRIDGE_TRUNCATED && out_count > out_buffer_.size())
        {
            out_buffer_.resize(out_count);
            rc = table_->update(handle_, c_dets.empty() ? nullptr : c_dets.data(), c_dets.size(),
                                dt, out_buffer_.data(), out_buffer_.size(), &out_count);
        }
        if (rc != TRACKER_BRIDGE_OK && rc != TRACKER_BRIDGE_TRUNCATED)
        {
            throw std::runtime_error("tracker plugin '" + name_ + "' update() failed: " +
                                     plugin_error(table_));
        }

        std::vector<TrackResult> results;
        const std::size_t count = std::min(out_count, out_buffer_.size());
        results.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const CTrackResult& r = out_buffer_[i];
            results.push_back(TrackResult{r.track_id, r.x, r.y, r.w, r.h, r.score});
        }
        return results;
    }

    std::string register_tracker_plugin(TrackerRegistry& registry,
                                        const std::filesystem::path& plugin_path,
                                        const std::string& config_json)
    {
        auto library = std::make_shared<SharedLibrary>(plugin_path);
        const sushitrack_tracker_plugin_v1_t* table = load_tracker_table(*library);
        const char* plugin_name = table->name();
        if (plugin_name == nullptr || plugin_name[0] == '\0')
            throw std::runtime_error("tracker plugin '" + plugin_path.string() + "' has empty name");
        std::string registered = plugin_name;
        registry.register_tracker(registered, [library, table, config_json]()
        {
            return std::make_unique<PluginTrackerAdapter>(library, table, config_json);
        });
        return registered;
    }

} // namespace TrackerBridge
