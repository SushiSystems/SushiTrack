/**************************************************************************/
/* box_pair_geometry.hpp                                                  */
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
 * @file box_pair_geometry.hpp
 * @brief Measures the overlap, the enclosing box and the centre offset of two boxes.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>

#include <SushiTrack/detection/rect.hpp>

namespace SushiTrack::Detail
{
    /// @brief Smallest denominator the box kernels divide by.
    inline constexpr float K_MIN_EXTENT = 1e-6f;

    /// @brief Cost of a pair the association must never take.
    inline constexpr float K_FORBIDDEN_PAIR_COST = 1e4f;

    /** @brief Holds what the enclosing-box costs read of one pair of boxes. */
    struct BoxPairGeometry
    {
            float iou;              /**< Intersection over union. */
            float united;           /**< Area of the union. */
            float shared_height;    /**< Height both boxes cover. */
            float enclosing_width;  /**< Width of the smallest box around both. */
            float enclosing_height; /**< Height of the smallest box around both. */
            float centre_dx;        /**< Horizontal offset between the centres. */
            float centre_dy;        /**< Vertical offset between the centres. */
    };

    /** @brief Returns whether the areas of @p a and @p b differ by more than @p max_ratio. */
    [[nodiscard]] inline bool differs_in_area(const Rect<float>& a, const Rect<float>& b,
                                              float max_ratio)
    {
        const float area_a = a.width() * a.height();
        const float area_b = b.width() * b.height();
        return std::max(area_a, area_b) >
               max_ratio * std::max(K_MIN_EXTENT, std::min(area_a, area_b));
    }

    /**
     * @brief Returns the geometry of @p a and @p b.
     * @param offset Pixels added to every extent: 1 for inclusive pixel boxes, else 0.
     */
    [[nodiscard]] inline BoxPairGeometry measure_box_pair(const Rect<float>& a,
                                                          const Rect<float>& b, float offset)
    {
        const float right_a = a.x() + a.width();
        const float right_b = b.x() + b.width();
        const float bottom_a = a.y() + a.height();
        const float bottom_b = b.y() + b.height();

        const float shared_width =
            std::max(0.0f, std::min(right_a, right_b) - std::max(a.x(), b.x()) + offset);
        const float shared_height =
            std::max(0.0f, std::min(bottom_a, bottom_b) - std::max(a.y(), b.y()) + offset);
        const float intersection = shared_width * shared_height;
        const float united = (a.width() + offset) * (a.height() + offset) +
                             (b.width() + offset) * (b.height() + offset) - intersection;

        return {intersection / std::max(K_MIN_EXTENT, united),
                united,
                shared_height,
                std::max(right_a, right_b) - std::min(a.x(), b.x()) + offset,
                std::max(bottom_a, bottom_b) - std::min(a.y(), b.y()) + offset,
                (a.x() + a.width() * 0.5f) - (b.x() + b.width() * 0.5f),
                (a.y() + a.height() * 0.5f) - (b.y() + b.height() * 0.5f)};
    }

    /**
     * @brief Returns 1 minus the product of the IoU and the share of the enclosing height that
     *        both boxes cover, or the forbidden cost when the areas differ too much.
     * @param max_area_ratio Largest allowed ratio between the two areas.
     * @param offset Pixels added to every extent: 1 for inclusive pixel boxes, else 0.
     */
    [[nodiscard]] inline float height_iou_cost(const Rect<float>& a, const Rect<float>& b,
                                               float max_area_ratio, float offset)
    {
        if (differs_in_area(a, b, max_area_ratio))
            return K_FORBIDDEN_PAIR_COST;

        const BoxPairGeometry pair = measure_box_pair(a, b, offset);
        return 1.0f -
               pair.iou * pair.shared_height / std::max(K_MIN_EXTENT, pair.enclosing_height);
    }
} // namespace SushiTrack::Detail
