/**************************************************************************/
/* compile_track_overlay.cpp                                              */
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
 * @file compile_track_overlay.cpp
 * @brief Compile-time checks for TrackOverlay.
 * @author Mustafa Garip
 */

#include <opencv/track_overlay.hpp>

#include <type_traits>

static_assert(std::is_default_constructible_v<SushiTrack::Inference::TrackOverlay>,
              "TrackOverlay must need no configuration");
static_assert(std::is_final_v<SushiTrack::Inference::TrackOverlay>, "TrackOverlay must be final");
