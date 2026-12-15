/**************************************************************************/
/* observation_momentum_decorator.cpp                                     */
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
 * @file observation_momentum_decorator.cpp
 * @brief Defines the decorator that re-ranks costs by observed motion direction.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/observation_momentum_decorator.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include <SushiTrack/tracking/kinematic_state.hpp>
#include <SushiTrack/tracking/tracklet.hpp>

namespace SushiTrack
{
    /**
     * @brief Computes bounded directional bonus weight for one track/detection pair.
     * @param track Source tracklet supplying observed direction.
     * @return Bounded bonus weight.
     */
    float ObservationMomentumDecorator::effective_weight(const TrackletPtr& track) const
    {
        if (vdc_weight_ <= 0.0f)
            return 0.0f;
        if (!track->has_obs_velocity() || !track->has_last_observation())
            return 0.0f;
        if (track->get_obs_speed() < min_velocity_)
            return 0.0f;
        if (track->get_frames_since_observation() > max_age_)
            return 0.0f;

        switch (track->get_kinematic_state())
        {
            case KinematicState::Cruising: return vdc_weight_;
            case KinematicState::Maneuvering: return vdc_weight_ * maneuver_weight_scale_;
            default: return 0.0f; // Stationary/Coasting: stored direction is meaningless.
        }
    }

    /**
     * @brief Returns the centre of @p box.
     */
    ObservationMomentumDecorator::Centre
    ObservationMomentumDecorator::centre_of(const Rect<float>& box)
    {
        return {box.x() + box.width() * 0.5f, box.y() + box.height() * 0.5f};
    }

    /**
     * @brief Returns the last observation and direction of @p track.
     */
    ObservationMomentumDecorator::Motion
    ObservationMomentumDecorator::motion_of(const Tracklet& track)
    {
        return {centre_of(track.get_last_observation()), track.get_obs_velocity_x(),
                track.get_obs_velocity_y()};
    }

    /**
     * @brief Returns the bounded directional bonus for one track/detection pair.
     * @param weight Effective bound for the track; zero or less gives no bonus.
     */
    float ObservationMomentumDecorator::momentum_bonus(const Motion& motion,
                                                       const Centre& detection, float weight)
    {
        if (weight <= 0.0f)
            return 0.0f;

        const float ddx = detection.x - motion.origin.x;
        const float ddy = detection.y - motion.origin.y;
        const float dn = std::sqrt(ddx * ddx + ddy * ddy);
        if (dn < 1e-3f)
            return 0.0f;

        const float cos_theta = (motion.direction_x * ddx + motion.direction_y * ddy) / dn;
        return std::clamp(weight * cos_theta, -weight, weight);
    }

    /**
     * @brief Computes inner costs and applies the momentum re-ranking in place.
     * @param a Collection of source tracklets.
     * @param b Collection of target tracklets (observations).
     * @param out_matrix Output cost matrix populated by inner calculator and re-ranked.
     */
    void ObservationMomentumDecorator::calculate(const std::vector<TrackletPtr>& __restrict a,
                                                 const std::vector<TrackletPtr>& __restrict b,
                                                 CostMatrix& __restrict out_matrix)
    {
        inner_->calculate(a, b, out_matrix);
        if (a.empty() || b.empty() || vdc_weight_ <= 0.0f)
            return;

        constexpr float K_SENTINEL = 1e3f;

        centres_.resize(b.size());
        for (size_t j = 0; j < b.size(); ++j)
            centres_[j] = centre_of(b[j]->get_rect());

        for (size_t i = 0; i < a.size(); ++i)
        {
            const float weight = effective_weight(a[i]);
            if (weight <= 0.0f)
                continue;

            const Motion motion = motion_of(*a[i]);
            float* costs = out_matrix.data() + i * b.size();

            for (size_t j = 0; j < centres_.size(); ++j)
            {
                if (costs[j] >= K_SENTINEL)
                    continue;
                costs[j] -= momentum_bonus(motion, centres_[j], weight);
            }
        }
    }

    /**
     * @brief Computes the momentum-adjusted association cost for a single pair.
     * @param a Source tracklet for association.
     * @param b Candidate tracklet for association.
     * @return Re-ranked association cost.
     */
    float ObservationMomentumDecorator::calculate_single(const TrackletPtr& a,
                                                         const TrackletPtr& b) const
    {
        float c = inner_->calculate_single(a, b);
        if (c >= 1e3f)
            return c;
        return c - momentum_bonus(motion_of(*a), centre_of(b->get_rect()), effective_weight(a));
    }
} // namespace SushiTrack
