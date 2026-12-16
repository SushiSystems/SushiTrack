/**************************************************************************/
/* compile_tracker_plugin_v1.cpp                                          */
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
 * @file compile_tracker_plugin_v1.cpp
 * @brief Compile-time checks for the tracker plugin v1 C ABI table.
 * @author Mustafa Garip
 */

#include <tracker_plugin_v1.h>

#include <type_traits>

static_assert(std::is_standard_layout_v<sushitrack_tracker_plugin_v1_t>,
              "C plugin table must stay standard layout");
static_assert(SUSHITRACK_TRACKER_PLUGIN_ABI_V1 == 1u,
              "v1 ABI constant must stay 1");
