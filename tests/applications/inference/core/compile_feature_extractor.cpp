/**************************************************************************/
/* compile_feature_extractor.cpp                                          */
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
 * @file compile_feature_extractor.cpp
 * @brief Compile-time checks for FeatureExtractor and NullFeatureExtractor.
 * @author Mustafa Garip
 */

#include <core/feature_extractor.hpp>

#include <type_traits>

static_assert(std::is_abstract_v<SushiTrack::Inference::FeatureExtractor>,
              "FeatureExtractor must be an abstract interface");
static_assert(std::is_final_v<SushiTrack::Inference::NullFeatureExtractor>,
              "NullFeatureExtractor must be final");
