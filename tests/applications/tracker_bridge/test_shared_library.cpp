/**************************************************************************/
/* test_shared_library.cpp                                                */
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
 * @file test_shared_library.cpp
 * @brief Unit tests for the RAII SharedLibrary dynamic loader.
 * @author Mustafa Garip
 */

#include <shared_library.hpp>

#include <stdexcept>
#include <gtest/gtest.h>

namespace TrackerBridge
{
    TEST(Medium_SharedLibraryTest, MissingPathThrows)
    {
        EXPECT_THROW((void)SharedLibrary("missing_sushitrack_shared_lib.bin"),
                     std::runtime_error);
    }
} // namespace TrackerBridge
