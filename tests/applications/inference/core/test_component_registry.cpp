/**************************************************************************/
/* test_component_registry.cpp                                            */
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
 * @file test_component_registry.cpp
 * @brief Unit tests for ComponentRegistry case-insensitive lookup and registration.
 * @author Mustafa Garip
 */

#include <core/component_registry.hpp>

#include <memory>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_ComponentRegistryTest, LookupIsCaseInsensitiveAndListsNames)
    {
        DetectorRegistry registry;
        registry.register_component("SushiAI", []() -> std::unique_ptr<Detector> { return nullptr; });
        EXPECT_EQ(registry.create("sushiai"), nullptr);
        EXPECT_EQ(registry.create("SUSHIAI"), nullptr);
        EXPECT_EQ(registry.create("missing"), nullptr);
        ASSERT_EQ(registry.registered_names().size(), 1u);
        EXPECT_EQ(registry.registered_names()[0], "sushiai");
    }
} // namespace SushiTrack::Inference
