/**************************************************************************/
/* test_plugin_detector.cpp                                               */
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
 * @file test_plugin_detector.cpp
 * @brief Unit tests for PluginDetector loading error handling.
 * @author Mustafa Garip
 */

#include <core/plugin_detector.hpp>

#include <stdexcept>
#include <gtest/gtest.h>

namespace SushiTrack::Inference
{
    TEST(Small_PluginDetectorTest, MissingPluginPathThrows)
    {
        EXPECT_THROW((void)PluginDetector("no_such_detector_plugin.bin"), std::runtime_error);
    }
} // namespace SushiTrack::Inference
