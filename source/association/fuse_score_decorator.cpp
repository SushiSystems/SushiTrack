/**************************************************************************/
/* fuse_score_decorator.cpp                                               */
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
 * @file fuse_score_decorator.cpp
 * @brief Defines the decorator that scales costs by detection score.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/fuse_score_decorator.hpp>

#include <algorithm>
#include <vector>

#include <SushiTrack/tracking/tracklet.hpp>

namespace SushiTrack
{
    /**
     * @brief Applies score-weighted rescaling to an inner cost matrix.
     * @param a Collection of source tracklets.
     * @param b Collection of target tracklets (observations).
     * @param out_matrix Output cost matrix populated by inner calculator and rescaled.
     */
    void FuseScoreDecorator::calculate(const std::vector<TrackletPtr>& __restrict a,
                                       const std::vector<TrackletPtr>& __restrict b,
                                       CostMatrix& __restrict out_matrix)
    {
        inner_->calculate(a, b, out_matrix);
        if (a.empty() || b.empty())
            return;

        constexpr float K_SENTINEL = 1e3f;

        scores_.resize(b.size());
        for (size_t j = 0; j < b.size(); ++j)
            scores_[j] = std::clamp(b[j]->get_score(), 0.0f, 1.0f);

        for (size_t i = 0; i < a.size(); ++i)
        {
            float* costs = out_matrix.data() + i * b.size();
            for (size_t j = 0; j < scores_.size(); ++j)
            {
                if (costs[j] >= K_SENTINEL)
                    continue;
                costs[j] = 1.0f - (1.0f - costs[j]) * scores_[j];
            }
        }
    }

    /**
     * @brief Single-pair score-weighted cost.
     * @param a Source tracklet.
     * @param b Candidate tracklet.
     * @return Score-fused association cost.
     */
    float FuseScoreDecorator::calculate_single(const TrackletPtr& a, const TrackletPtr& b) const
    {
        float c = inner_->calculate_single(a, b);
        if (c >= 1e3f)
            return c;
        const float score = std::clamp(b->get_score(), 0.0f, 1.0f);
        return 1.0f - (1.0f - c) * score;
    }
} // namespace SushiTrack
