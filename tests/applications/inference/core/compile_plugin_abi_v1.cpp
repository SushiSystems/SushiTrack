/**************************************************************************/
/* compile_plugin_abi_v1.cpp                                              */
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
 * @file compile_plugin_abi_v1.cpp
 * @brief Compile-time checks for the detector and extractor plugin v1 C ABI tables.
 * @author Mustafa Garip
 */

#include <core/plugin_abi_v1.h>

#include <type_traits>

static_assert(std::is_standard_layout_v<sushitrack_detector_plugin_v1_t>,
              "Detector plugin table must be standard layout");
static_assert(std::is_standard_layout_v<sushitrack_reid_plugin_v1_t>,
              "Extractor plugin table must be standard layout");
static_assert(SUSHITRACK_INFER_PLUGIN_ABI_V1 == 1u, "Plugin ABI v1 constant must stay 1");
