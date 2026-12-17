/**************************************************************************/
/* last_observation_cost_calculator.cpp                                   */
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
 * @file last_observation_cost_calculator.cpp
 * @brief Defines the cost between the last observed box of a track and a detection.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/last_observation_cost_calculator.hpp>

#include <cstddef>
#include <vector>

#include <SushiTrack/tracking/tracklet.hpp>

#include <association/box_pair_geometry.hpp>

namespace SushiTrack
{
    /** @brief Fills @p out_matrix with the cost of every track and detection pair. */
    void LastObservationCostCalculator::calculate(const std::vector<TrackletPtr>& __restrict a,
                                                  const std::vector<TrackletPtr>& __restrict b,
                                                  CostMatrix& __restrict out_matrix)
    {
        out_matrix.resize(a.size(), b.size(), Detail::K_FORBIDDEN_PAIR_COST);
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            for (std::size_t j = 0; j < b.size(); ++j)
                out_matrix(i, j) = calculate_single(a[i], b[j]);
        }
    }

    /** @brief Returns the cost of one track and detection pair. */
    float LastObservationCostCalculator::calculate_single(const TrackletPtr& a,
                                                          const TrackletPtr& b) const
    {
        if (!a->has_last_observation())
            return Detail::K_FORBIDDEN_PAIR_COST;
        return Detail::height_iou_cost(a->get_last_observation(), b->get_rect(), max_area_ratio_,
                                       iou_plus_one_ ? 1.0f : 0.0f);
    }
} // namespace SushiTrack
