/**************************************************************************/
/* last_observation_cost_calculator.hpp                                   */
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
 * @file last_observation_cost_calculator.hpp
 * @brief Declares the cost between the last observed box of a track and a detection.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

#include <SushiTrack/association/cost_calculator.hpp>

namespace SushiTrack
{
    /**
     * @brief Compares a detection with where a track was last observed.
     *
     * The predicted box of an unobserved track drifts; its last observation does not. The cost
     * is the height-modulated IoU cost, and a track never observed is forbidden to every column.
     */
    class LastObservationCostCalculator final : public CostCalculator
    {
        public:
            /**
             * @brief Initializes the calculator.
             * @param max_area_ratio Largest allowed ratio between the areas of a pair.
             * @param iou_plus_one Whether extents count inclusive pixels.
             */
            explicit LastObservationCostCalculator(float max_area_ratio = 4.0f,
                                                   bool iou_plus_one = false)
                : max_area_ratio_(max_area_ratio), iou_plus_one_(iou_plus_one)
            {
            }

            /** @brief Fills @p out_matrix with the cost of every track and detection pair. */
            void calculate(const std::vector<TrackletPtr>& __restrict a,
                           const std::vector<TrackletPtr>& __restrict b,
                           CostMatrix& __restrict out_matrix) override;

            /** @brief Returns the cost of one track and detection pair. */
            [[nodiscard]] float calculate_single(const TrackletPtr& a,
                                                 const TrackletPtr& b) const override;

        private:
            float max_area_ratio_;
            bool iou_plus_one_;
    };
} // namespace SushiTrack
