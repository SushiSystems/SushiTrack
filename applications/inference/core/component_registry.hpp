/**************************************************************************/
/* component_registry.hpp                                                 */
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
 * @file component_registry.hpp
 * @brief Declares value-typed DetectorRegistry and FeatureExtractorRegistry.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <cctype>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <core/detector.hpp>
#include <core/feature_extractor.hpp>

namespace SushiTrack::Inference
{
    /** @brief Value-typed name-to-factory registry for pluggable inference components. */
    template<typename Interface>
    class ComponentRegistry final
    {
        public:
            /** @brief Builds one component instance. */
            using Creator = std::function<std::unique_ptr<Interface>()>;

            /** @brief Registers @p creator under case-folded @p name. */
            void register_component(const std::string& name, Creator creator)
            {
                creators_[fold(name)] = std::move(creator);
            }

            /** @brief Returns a new component for @p name, or nullptr when absent. */
            [[nodiscard]] std::unique_ptr<Interface> create(const std::string& name) const
            {
                const auto it = creators_.find(fold(name));
                return it == creators_.end() ? nullptr : it->second();
            }

            /** @brief Returns all registered component names sorted ascending. */
            [[nodiscard]] std::vector<std::string> registered_names() const
            {
                std::vector<std::string> names;
                names.reserve(creators_.size());
                for (const auto& entry : creators_)
                    names.push_back(entry.first);
                std::sort(names.begin(), names.end());
                return names;
            }

        private:
            /** @brief Lower-cases @p text for case-insensitive lookup. */
            [[nodiscard]] static std::string fold(std::string text)
            {
                std::transform(text.begin(), text.end(), text.begin(),
                               [](unsigned char c)
                               {
                                   return static_cast<char>(std::tolower(c));
                               });
                return text;
            }

            std::unordered_map<std::string, Creator> creators_; /**< Registered factories. */
    };

    /** @brief Registry of Detector implementations. */
    using DetectorRegistry = ComponentRegistry<Detector>;

    /** @brief Registry of FeatureExtractor implementations. */
    using FeatureExtractorRegistry = ComponentRegistry<FeatureExtractor>;

} // namespace SushiTrack::Inference
