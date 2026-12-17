/**************************************************************************/
/* diou_cost_calculator.cpp                                               */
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
 * @file diou_cost_calculator.cpp
 * @brief Defines the distance-IoU cost calculator.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/diou_cost_calculator.hpp>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <SushiTrack/tracking/tracklet.hpp>

#include <association/box_pair_geometry.hpp>

namespace SushiTrack
{
    /** @brief Returns the Distance-IoU (DIoU) cost of pairing @p a with @p b. */
    float DIoUCostCalculator::pair_cost(const Rect<float>& a, const Rect<float>& b) const
    {
        if (Detail::differs_in_area(a, b, max_area_ratio_))
            return Detail::K_FORBIDDEN_PAIR_COST;

        const Detail::BoxPairGeometry pair =
            Detail::measure_box_pair(a, b, iou_plus_one_ ? 1.0f : 0.0f);
        const float offset_squared =
            pair.centre_dx * pair.centre_dx + pair.centre_dy * pair.centre_dy;
        const float diagonal_squared = pair.enclosing_width * pair.enclosing_width +
                                       pair.enclosing_height * pair.enclosing_height;
        return 1.0f - pair.iou + offset_squared / std::max(Detail::K_MIN_EXTENT, diagonal_squared);
    }

    /** @brief Fills @p out_matrix with the Distance-IoU (DIoU) cost of every pair. */
    void DIoUCostCalculator::calculate(const std::vector<TrackletPtr>& __restrict a,
                                       const std::vector<TrackletPtr>& __restrict b,
                                       CostMatrix& __restrict out_matrix)
    {
        out_matrix.resize(a.size(), b.size(), Detail::K_FORBIDDEN_PAIR_COST);
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            const Rect<float>& row = a[i]->get_rect();
            for (std::size_t j = 0; j < b.size(); ++j)
                out_matrix(i, j) = pair_cost(row, b[j]->get_rect());
        }
    }

    /** @brief Returns the Distance-IoU (DIoU) cost of one pair. */
    float DIoUCostCalculator::calculate_single(const TrackletPtr& a, const TrackletPtr& b) const
    {
        return pair_cost(a->get_rect(), b->get_rect());
    }
} // namespace SushiTrack
