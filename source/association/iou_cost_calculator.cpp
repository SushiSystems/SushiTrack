/**************************************************************************/
/* iou_cost_calculator.cpp                                                */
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
 * @file iou_cost_calculator.cpp
 * @brief Defines the IoU cost calculator.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/iou_cost_calculator.hpp>

#include <algorithm>
#include <vector>

#include <SushiTrack/tracking/tracklet.hpp>

namespace SushiTrack
{
    /**
     * @brief Returns the per-box numbers of @p box.
     * @param box Box of a tracklet or a detection.
     */
    IoUCostCalculator::BoxTerms IoUCostCalculator::terms_of(const Rect<float>& box) const
    {
        const float offset = iou_plus_one_ ? 1.0f : 0.0f;
        return {box.x(),
                box.y(),
                box.x() + box.width(),
                box.y() + box.height(),
                (box.width() + offset) * (box.height() + offset),
                box.width() * box.height()};
    }

    /**
     * @brief Returns the cost of pairing @p a with @p b.
     * @return 1 minus the IoU, or 1e4 when the two areas differ by more than the allowed ratio.
     */
    float IoUCostCalculator::pair_cost(const BoxTerms& a, const BoxTerms& b) const
    {
        // The area ratio is compared by a product, so a pair that does not overlap costs no division.
        const float larger = std::max(a.raw_area, b.raw_area);
        const float smaller = std::max(1e-6f, std::min(a.raw_area, b.raw_area));
        if (larger > max_area_ratio_ * smaller)
            return 1e4f;

        const float offset = iou_plus_one_ ? 1.0f : 0.0f;
        const float iw = std::min(a.right, b.right) - std::max(a.left, b.left) + offset;
        if (!(iw > 0))
            return 1.0f;

        const float ih = std::min(a.bottom, b.bottom) - std::max(a.top, b.top) + offset;
        if (!(ih > 0))
            return 1.0f;

        const float intersection = iw * ih;
        const float united = a.area + b.area - intersection;
        return 1.0f - (intersection / std::max(1e-6f, united));
    }

    /**
     * @brief Computes association costs using Intersection over Union (IoU).
     * @param a Input collection of source tracklets for association.
     * @param b Input collection of candidate tracklets for association.
     * @param out_matrix Reference to the cost matrix for result population.
     */
    void IoUCostCalculator::calculate(const std::vector<TrackletPtr>& __restrict a,
                                      const std::vector<TrackletPtr>& __restrict b,
                                      CostMatrix& __restrict out_matrix)
    {
        out_matrix.resize(a.size(), b.size(), 1.0f);

        if (a.empty() || b.empty())
            return;

        columns_.resize(b.size());
        for (size_t j = 0; j < b.size(); ++j)
            columns_[j] = terms_of(b[j]->get_rect());

        for (size_t i = 0; i < a.size(); ++i)
        {
            const BoxTerms row = terms_of(a[i]->get_rect());
            float* costs = out_matrix.data() + i * b.size();

            for (size_t j = 0; j < columns_.size(); ++j)
                costs[j] = pair_cost(row, columns_[j]);
        }
    }

    /**
     * @brief Computes the association cost for a single pair using Intersection over Union (IoU).
     * @param a Source tracklet for association.
     * @param b Candidate tracklet for association.
     * @return Calculated IoU-based cost.
     */
    float IoUCostCalculator::calculate_single(const TrackletPtr& a, const TrackletPtr& b) const
    {
        return pair_cost(terms_of(a->get_rect()), terms_of(b->get_rect()));
    }
} // namespace SushiTrack
