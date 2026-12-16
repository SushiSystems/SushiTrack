/**************************************************************************/
/* compile_detector.cpp                                                   */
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
 * @file compile_detector.cpp
 * @brief Compile-time checks for the Detector interface and DetectionFilter.
 * @author Mustafa Garip
 */

#include <core/detector.hpp>

#include <type_traits>

static_assert(std::is_abstract_v<SushiTrack::Inference::Detector>,
              "Detector must be an abstract interface");
static_assert(std::has_virtual_destructor_v<SushiTrack::Inference::Detector>,
              "Detector must have a virtual destructor");
static_assert(std::is_default_constructible_v<SushiTrack::Inference::DetectionFilter>,
              "DetectionFilter must be default constructible");
