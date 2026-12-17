/**************************************************************************/
/* usable_box.hpp                                                         */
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
 * @file usable_box.hpp
 * @brief Declares the test a detection box passes before the tracker reads it.
 * @author Mustafa Garip
 */

#pragma once

#include <cmath>

#include <SushiTrack/detection/rect.hpp>

#include <detection/finite_value.hpp>

namespace SushiTrack
{
    /// @brief Largest magnitude of a box number, 2^24: above it a float skips whole pixels.
    inline constexpr float K_MAX_BOX_MAGNITUDE = 16777216.0f;

    /** @brief Returns whether @p value is finite and no larger than the box limit. */
    [[nodiscard]] inline bool is_usable_coordinate(float value) noexcept
    {
        return !is_non_finite(value) && std::fabs(value) <= K_MAX_BOX_MAGNITUDE;
    }

    /** @brief Returns whether @p box has usable coordinates and a positive width and height. */
    [[nodiscard]] inline bool is_usable_box(const Rect<float>& box) noexcept
    {
        return is_usable_coordinate(box.x()) && is_usable_coordinate(box.y()) &&
               is_usable_coordinate(box.width()) && is_usable_coordinate(box.height()) &&
               box.width() > 0.0f && box.height() > 0.0f;
    }
} // namespace SushiTrack
