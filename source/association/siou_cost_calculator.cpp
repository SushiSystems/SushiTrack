/**************************************************************************/
/* siou_cost_calculator.cpp                                               */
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
 * @file siou_cost_calculator.cpp
 * @brief Defines the SCYLLA-IoU cost calculator.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/siou_cost_calculator.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <SushiTrack/tracking/tracklet.hpp>

#include <association/box_pair_geometry.hpp>

namespace SushiTrack
{
    namespace
    {
        /** @brief Returns the SIoU shape term of two extents along one axis. */
        float extent_cost(float a, float b)
        {
            const float relative = std::fabs(a - b) / std::max({Detail::K_MIN_EXTENT, a, b});
            const float share = 1.0f - std::exp(-relative);
            const float squared = share * share;
            return squared * squared;
        }
    } // namespace

    /** @brief Returns the SCYLLA-IoU (SIoU) cost of pairing @p a with @p b. */
    float SIoUCostCalculator::pair_cost(const Rect<float>& a, const Rect<float>& b) const
    {
        if (Detail::differs_in_area(a, b, max_area_ratio_))
            return Detail::K_FORBIDDEN_PAIR_COST;

        const Detail::BoxPairGeometry pair =
            Detail::measure_box_pair(a, b, iou_plus_one_ ? 1.0f : 0.0f);
        const float dx = std::fabs(pair.centre_dx);
        const float dy = std::fabs(pair.centre_dy);
        const float distance_squared = dx * dx + dy * dy;

        // Equals sin(2 alpha), alpha being the angle between the centre line and either axis.
        const float angle_cost = 2.0f * dx * dy / std::max(Detail::K_MIN_EXTENT, distance_squared);
        const float gamma = 2.0f - angle_cost;

        const float dx_share = dx / std::max(Detail::K_MIN_EXTENT, pair.enclosing_width);
        const float dy_share = dy / std::max(Detail::K_MIN_EXTENT, pair.enclosing_height);
        const float distance_cost = 2.0f - std::exp(-gamma * dx_share * dx_share) -
                                    std::exp(-gamma * dy_share * dy_share);

        const float shape_cost =
            extent_cost(a.width(), b.width()) + extent_cost(a.height(), b.height());
        return 1.0f - pair.iou + 0.5f * (distance_cost + shape_cost);
    }

    /** @brief Fills @p out_matrix with the SCYLLA-IoU (SIoU) cost of every pair. */
    void SIoUCostCalculator::calculate(const std::vector<TrackletPtr>& __restrict a,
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

    /** @brief Returns the SCYLLA-IoU (SIoU) cost of one pair. */
    float SIoUCostCalculator::calculate_single(const TrackletPtr& a, const TrackletPtr& b) const
    {
        return pair_cost(a->get_rect(), b->get_rect());
    }
} // namespace SushiTrack
