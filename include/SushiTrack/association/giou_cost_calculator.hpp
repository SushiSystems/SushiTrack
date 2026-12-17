/**************************************************************************/
/* giou_cost_calculator.hpp                                               */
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
 * @file giou_cost_calculator.hpp
 * @brief Declares the generalised-IoU cost calculator.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

#include <SushiTrack/association/cost_calculator.hpp>
#include <SushiTrack/detection/rect.hpp>

namespace SushiTrack
{
    /**
     * @brief Generalized Intersection over Union (GIoU) cost calculator.
     *
     * Calculates costs based on the IoU and the ratio of empty space
     * in the smallest enclosing bounding box.
     */
    class GIoUCostCalculator final : public CostCalculator
    {
        public:
            /**
             * @brief Initializes the GIoU calculator.
             *
             * @param max_area_ratio Maximum allowed ratio between box areas.
             * @param iou_plus_one Controls the inversion formula for cost calculation.
             */
            explicit GIoUCostCalculator(float max_area_ratio = 4.0f, bool iou_plus_one = false)
                : max_area_ratio_(max_area_ratio), iou_plus_one_(iou_plus_one)
            {
            }

            /**
             * @brief Populates the cost matrix using GIoU metrics.
             *
             * @param a Collection of source tracklets.
             * @param b Collection of target tracklets (observations).
             * @param out_matrix Output cost matrix to be populated.
             */
            void calculate(const std::vector<TrackletPtr>& __restrict a,
                           const std::vector<TrackletPtr>& __restrict b,
                           CostMatrix& __restrict out_matrix) override;
            /**
             * @brief Computes the association cost for a single pair.
             *
             * @param a Source tracklet for association.
             * @param b Candidate tracklet for association.
             * @return float Calculated association cost.
             */
            [[nodiscard]] float calculate_single(const TrackletPtr& a,
                                                 const TrackletPtr& b) const override;

        private:
            /** @brief Returns the cost of pairing @p a with @p b. */
            [[nodiscard]] float pair_cost(const Rect<float>& a, const Rect<float>& b) const;

            float max_area_ratio_;
            bool iou_plus_one_;
    };
} // namespace SushiTrack
