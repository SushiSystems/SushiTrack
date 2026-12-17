/**************************************************************************/
/* tracker.cpp                                                            */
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
/*                                                                        */
/* Holds code ported from ByteTrack-cpp (MIT), see NOTICE.md              */
/* Copyright (c) 2022 Vertical Beach (lp6m, medalotte)                    */
/* Copyright (c) 2021 Yifu Zhang                                          */
/**************************************************************************/

/**
 * @file tracker.cpp
 * @brief Implements multi-object tracking orchestration and state estimation.
 * @author Mustafa Garip
 */

#include <SushiTrack/tracking/tracker.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>

#include <SushiTrack/association/lapjv_solver.hpp>
#include <SushiTrack/filtering/kalman_factory.hpp>
#include <SushiTrack/filtering/kalman_filter.hpp>
#include <SushiTrack/logging/log_throttle.hpp>
#include <SushiTrack/logging/logger.hpp>
#include <SushiTrack/profiling/profiler_keys.hpp>
#include <SushiTrack/profiling/profiling.hpp>
#include <SushiTrack/tracking/frame_timing_policy.hpp>
#include <SushiTrack/tracking/track_state.hpp>
#include <SushiTrack/tracking/tracking_log_category.hpp>
#include <SushiTrack/tracking/wall_clock_timing_policy.hpp>

#include <detection/finite_value.hpp>
#include <detection/usable_box.hpp>

namespace SushiTrack
{
    namespace Keys = ProfilerKeys;

    /**
     * @brief Initializes a new Tracker instance with algorithm components.
     * @param config Configuration parameters for tracking.
     * @param kf_factory Factory for generating state predictors.
     * @param solver Assignment solver implementation.
     */
    Tracker::Tracker(const TrackerConfig& config, std::shared_ptr<KalmanFactory> kf_factory,
                     std::unique_ptr<AssignmentSolver> solver,
                     std::shared_ptr<CostCalculator> high_conf_metric,
                     std::shared_ptr<CostCalculator> low_conf_metric,
                     std::shared_ptr<CostCalculator> tentative_metric,
                     std::shared_ptr<CostCalculator> duplicate_metric,
                     std::shared_ptr<CostCalculator> lost_recovery_metric,
                     std::shared_ptr<CostCalculator> observation_recovery_metric)
        : config_(config),
          timing_policy_(
              config.time_aware
                  ? std::shared_ptr<TimingPolicy>(
                        std::make_shared<WallClockTimingPolicy>(config.frame_rate))
                  : std::shared_ptr<TimingPolicy>(std::make_shared<FrameTimingPolicy>())),
          kf_factory_(kf_factory),
          solver_(std::move(solver)),
          high_conf_metric_(high_conf_metric),
          low_conf_metric_(low_conf_metric),
          tentative_metric_(tentative_metric),
          duplicate_metric_(duplicate_metric),
          lost_recovery_metric_(lost_recovery_metric),
          observation_recovery_metric_(observation_recovery_metric),
          frame_id_(0),
          track_id_count_(0),
          current_visit_id_(0)
    {
    }

    /**
     * @brief Generates a new state predictor instance using the configured factory.
     * @return Unique pointer to the initialized state predictor.
     */
    std::unique_ptr<StatePredictor> Tracker::create_kalman_filter() const
    {
        return kf_factory_->create();
    }

    /**
     * @brief Updates tracker state with a new set of observations.
     * @param objects Detected objects in the current frame.
     * @param dt Time interval elapsed since the previous update.
     * @return Collection of tracklets across all lifecycle states.
     */
    std::vector<Tracker::TrackletPtr> Tracker::update(const ObjectVector& objects, float dt)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_UPDATE, Keys::K_GROUP_TRACK);
        const float nominal_dt = 1.0f / static_cast<float>(std::max(1, config_.frame_rate));
        float effective_dt = dt;
        if (!config_.time_aware)
        {
            effective_dt = nominal_dt;
        }
        else if (is_non_finite(dt) || dt < 0.0f)
        {
            effective_dt = nominal_dt;
            static LogThrottle time_step_throttle;
            SUSHITRACK_LOG_WARN_LIMITED(K_TRACKING_LOG_CATEGORY, time_step_throttle,
                                        "Frame {}: dt {} is not a finite, non-negative interval; "
                                        "the nominal frame interval of {} s is used.",
                                        frame_id_ + 1, dt, effective_dt);
        }

        SUSHITRACK_LOG_TRACE(K_TRACKING_LOG_CATEGORY,
                             "Frame {}: Updating with {} detections, dt={}", frame_id_ + 1,
                             objects.size(), SushiLog::fixed(effective_dt, 4));

        frame_id_++;

        std::vector<TrackletPtr> activated_tracklets;
        std::vector<TrackletPtr> refind_tracklets;
        std::vector<TrackletPtr> lost_tracklets_curr;
        std::vector<TrackletPtr> removed_tracklets_curr;

        std::vector<TrackletPtr> det_high;
        std::vector<TrackletPtr> det_low;

        {
            SUSHITRACK_ZONE(Keys::K_ZONE_SPLIT, Keys::K_GROUP_DETECT);
            int unusable_objects = 0;
            for (const auto& obj : objects)
            {
                if (!is_usable_box(obj.rect) || is_non_finite(obj.prob))
                {
                    ++unusable_objects;
                    continue;
                }
                TrackletPtr tracklet = std::make_shared<Tracklet>(
                    nullptr, obj.rect, obj.label, obj.prob, obj.feature, config_.feature_momentum,
                    config_.enable_xyah, config_.max_feature_history, config_.ocm_delta_t,
                    config_.enable_oru);

                tracklet->set_timing_policy(timing_policy_);

                if (obj.prob >= config_.track_thresh)
                    det_high.push_back(tracklet);
                else
                    det_low.push_back(tracklet);
            }
            if (unusable_objects > 0)
            {
                static LogThrottle unusable_throttle;
                SUSHITRACK_LOG_WARN_LIMITED(K_TRACKING_LOG_CATEGORY, unusable_throttle,
                                            "Frame {}: {} of {} detections hold a non-finite, "
                                            "empty or oversized box or a non-finite score and "
                                            "were ignored.",
                                            frame_id_, unusable_objects, objects.size());
            }
        }
        SUSHITRACK_COUNTER(Keys::K_COUNTER_DETECTIONS_IN, Keys::K_UNIT_DETECTIONS, Set,
                           objects.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_DETECTIONS_HIGH, Keys::K_UNIT_DETECTIONS, Set,
                                det_high.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_DETECTIONS_LOW, Keys::K_UNIT_DETECTIONS, Set,
                                det_low.size());

        std::vector<TrackletPtr> tracklet_pool;
        std::vector<TrackletPtr> tentative_pool;
        std::vector<TrackletPtr> track_remaining;
        std::vector<TrackletPtr> det_high_remaining;
        std::vector<TrackletPtr> det_for_new_init;
        std::vector<TrackletPtr> det_low_remaining;
        std::vector<TrackletPtr> non_active_tracklets;

        if (config_.enable_tentative)
        {
            predict_tracks(tracklet_pool, tentative_pool, effective_dt);
        }
        else
        {
            SUSHITRACK_ZONE(Keys::K_ZONE_PREDICT, Keys::K_GROUP_FILTER);
            std::vector<TrackletPtr> active_tracklets;
            for (auto& s : tracked_tracklets_)
            {
                if (s->is_confirmed())
                    active_tracklets.push_back(s);
                else
                    non_active_tracklets.push_back(s);
            }
            tracklet_pool = joint_tracklets(active_tracklets, lost_tracklets_);

            for (auto& s : tracklet_pool)
                s->predict(effective_dt);
            for (auto& s : non_active_tracklets)
                s->predict(effective_dt);
        }

        SUSHITRACK_LOG_TRACE(
            K_TRACKING_LOG_CATEGORY, "Pools: tracklet={}, tentative={}, non_active={}",
            tracklet_pool.size(), tentative_pool.size(), non_active_tracklets.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_TRACKS_POOL, Keys::K_UNIT_TRACKS, Set,
                                tracklet_pool.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_TRACKS_TENTATIVE_IN, Keys::K_UNIT_TRACKS, Set,
                                tentative_pool.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_TRACKS_NON_ACTIVE, Keys::K_UNIT_TRACKS, Set,
                                non_active_tracklets.size());

        std::vector<TrackletPtr> active_pool;
        std::vector<TrackletPtr> lost_pool;

        if (lost_recovery_metric_)
        {
            for (auto& t : tracklet_pool)
            {
                if (t->get_track_state() == TrackState::Tracked)
                    active_pool.push_back(t);
                else
                    lost_pool.push_back(t);
            }
        }
        else
        {
            active_pool = tracklet_pool;
        }

        match_high_confidence(active_pool, det_high, activated_tracklets, refind_tracklets,
                              track_remaining, det_high_remaining);

        SUSHITRACK_LOG_TRACE(K_TRACKING_LOG_CATEGORY,
                             "High-conf match: matches={}, remaining_tracks={}, remaining_dets={}",
                             activated_tracklets.size() + refind_tracklets.size(),
                             track_remaining.size(), det_high_remaining.size());
        SUSHITRACK_COUNTER(Keys::K_COUNTER_MATCHES_HIGH, Keys::K_UNIT_TRACKS, Set,
                           activated_tracklets.size() + refind_tracklets.size());

        [[maybe_unused]] const size_t activated_before_low = activated_tracklets.size();
        match_low_confidence(track_remaining, det_low, activated_tracklets, lost_tracklets_curr,
                             det_low_remaining, effective_dt);

        SUSHITRACK_LOG_TRACE(K_TRACKING_LOG_CATEGORY,
                             "Low-conf match: newly_lost={}, remaining_dets={}",
                             lost_tracklets_curr.size(), det_low_remaining.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_MATCHES_LOW, Keys::K_UNIT_TRACKS, Set,
                                activated_tracklets.size() - activated_before_low);
        SUSHITRACK_COUNTER(Keys::K_COUNTER_TRACKS_NEWLY_LOST, Keys::K_UNIT_TRACKS, Set,
                           lost_tracklets_curr.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_DETECTIONS_LOW_REMAINING, Keys::K_UNIT_DETECTIONS,
                                Set, det_low_remaining.size());

        std::vector<TrackletPtr> det_final_remaining = det_high_remaining;
        if (lost_recovery_metric_ && !lost_pool.empty())
            match_lost_recovery(lost_pool, det_high_remaining, refind_tracklets,
                                det_final_remaining);
        if (observation_recovery_metric_)
            match_last_observation(tracklet_pool, det_final_remaining, refind_tracklets);

        for (auto& t : lost_pool)
        {
            if (t->get_track_state() == TrackState::Lost)
                lost_tracklets_curr.push_back(t);
        }
        SUSHITRACK_LOG_TRACE(K_TRACKING_LOG_CATEGORY, "Lost recovery: recovered={}",
                             refind_tracklets.size());
        SUSHITRACK_COUNTER(Keys::K_COUNTER_TRACKS_RECOVERED, Keys::K_UNIT_TRACKS, Set,
                           refind_tracklets.size());

        [[maybe_unused]] const size_t activated_before_stage = activated_tracklets.size();
        [[maybe_unused]] const size_t ids_before_stage = track_id_count_;
        if (config_.enable_tentative)
        {
            SUSHITRACK_ZONE(Keys::K_ZONE_TENTATIVE, Keys::K_GROUP_ASSOCIATE);
            std::vector<TrackletPtr> tentative_next;
            std::vector<TrackletPtr> removed_tentative_curr;

            match_tentative(tentative_pool, det_final_remaining, det_low_remaining,
                            activated_tracklets, tentative_next, removed_tentative_curr,
                            det_for_new_init);

            std::vector<TrackletPtr> newborn_tentative;
            // Every track with a detection this frame is in one of these two lists.
            suppress_overlapping_inits(det_for_new_init, activated_tracklets);
            suppress_overlapping_inits(det_for_new_init, refind_tracklets);
            initialize_tentative(det_for_new_init, newborn_tentative);
            tentative_next = joint_tracklets(tentative_next, newborn_tentative);

            removed_tracklets_curr =
                joint_tracklets(removed_tracklets_curr, removed_tentative_curr);
            tentative_tracklets_ = tentative_next;

            SUSHITRACK_LOG_TRACE(
                K_TRACKING_LOG_CATEGORY,
                "Tentative stage: promoted={}, remaining={}, removed={}, new_inits={}",
                activated_tracklets.size(), tentative_tracklets_.size(),
                removed_tentative_curr.size(), det_for_new_init.size());
        }
        else
        {
            SUSHITRACK_ZONE(Keys::K_ZONE_UNCONFIRMED, Keys::K_GROUP_ASSOCIATE);
            match_unconfirmed(non_active_tracklets, det_final_remaining, activated_tracklets,
                              removed_tracklets_curr);
            tentative_tracklets_.clear();
        }
        SUSHITRACK_COUNTER(Keys::K_COUNTER_TENTATIVE_CONFIRMED, Keys::K_UNIT_TRACKS, Set,
                           activated_tracklets.size() - activated_before_stage);
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_TENTATIVE_REMOVED, Keys::K_UNIT_TRACKS, Set,
                                removed_tracklets_curr.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_TRACKS_STARTED, Keys::K_UNIT_TRACKS, Set,
                                track_id_count_ - ids_before_stage);

        cleanup_lost(removed_tracklets_curr);

        finalize_lists(activated_tracklets, refind_tracklets, lost_tracklets_curr,
                       removed_tracklets_curr);

        SUSHITRACK_LOG_TRACE(K_TRACKING_LOG_CATEGORY,
                             "Cycle complete: tracked={}, lost={}, tentative={}, removed={}",
                             tracked_tracklets_.size(), lost_tracklets_.size(),
                             tentative_tracklets_.size(), removed_tracklets_curr.size());
        SUSHITRACK_COUNTER(Keys::K_COUNTER_ALIVE_TRACKED, Keys::K_UNIT_TRACKS, Set,
                           tracked_tracklets_.size());
        SUSHITRACK_COUNTER(Keys::K_COUNTER_ALIVE_LOST, Keys::K_UNIT_TRACKS, Set,
                           lost_tracklets_.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_ALIVE_TENTATIVE, Keys::K_UNIT_TRACKS, Set,
                                tentative_tracklets_.size());
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_REMOVED, Keys::K_UNIT_TRACKS, Set,
                                removed_tracklets_curr.size());

        std::vector<TrackletPtr> output;
        output.reserve(tracked_tracklets_.size() + lost_tracklets_.size() +
                       tentative_tracklets_.size() + removed_tracklets_curr.size());

        output.insert(output.end(), tracked_tracklets_.begin(), tracked_tracklets_.end());
        output.insert(output.end(), lost_tracklets_.begin(), lost_tracklets_.end());
        output.insert(output.end(), tentative_tracklets_.begin(), tentative_tracklets_.end());
        output.insert(output.end(), removed_tracklets_curr.begin(), removed_tracklets_curr.end());

        return output;
    }

    /**
     * @brief Fills @p out with the costs @p metric gives for @p tracks against @p detections.
     * @param metric Cost calculator of the stage.
     * @param tracks Rows of the matrix.
     * @param detections Columns of the matrix.
     * @param out Matrix filled in place.
     */
    void Tracker::calculate_costs(CostCalculator& metric, const std::vector<TrackletPtr>& tracks,
                                  const std::vector<TrackletPtr>& detections,
                                  CostMatrix& out) const
    {
        SUSHITRACK_ZONE_FINE(Keys::K_ZONE_COST_MATRIX, Keys::K_GROUP_ASSOCIATE);
        metric.calculate(tracks, detections, out);
        SUSHITRACK_COUNTER_FINE(Keys::K_COUNTER_COST_CELLS, Keys::K_UNIT_CELLS, Add,
                                tracks.size() * detections.size());
    }

    /**
     * @brief Propagates all tracked and lost tracklets to the current timestamp.
     * @param tracklet_pool Output collection of predicted tracked and lost tracklets.
     * @param tentative_tracks Output collection of predicted tentative tracklets.
     * @param dt Time interval for state propagation.
     */
    void Tracker::predict_tracks(std::vector<TrackletPtr>& tracklet_pool,
                                 std::vector<TrackletPtr>& tentative_tracks, float dt)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_PREDICT, Keys::K_GROUP_FILTER);
        std::vector<TrackletPtr> tracked_pool;
        tracked_pool.reserve(tracked_tracklets_.size());

        for (auto& s : tracked_tracklets_)
        {
            if (s->get_track_state() == TrackState::Tracked && s->is_confirmed())
                tracked_pool.push_back(s);
        }

        tracklet_pool = joint_tracklets(tracked_pool, lost_tracklets_);

        for (auto& s : tracklet_pool)
            s->predict(dt);

        tentative_tracks = tentative_tracklets_;
        for (auto& s : tentative_tracks)
            s->predict(dt);
    }

    /**
     * @brief Associates candidate tracks with high-confidence detections.
     * @param tracklet_pool Candidate tracklets for matching.
     * @param det_high High-confidence observations.
     */
    void Tracker::match_high_confidence(std::vector<TrackletPtr>& tracklet_pool,
                                        std::vector<TrackletPtr>& det_high,
                                        std::vector<TrackletPtr>& activated_tracklets,
                                        std::vector<TrackletPtr>& refind_tracklets,
                                        std::vector<TrackletPtr>& track_remaining,
                                        std::vector<TrackletPtr>& det_high_remaining)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_MATCH_HIGH, Keys::K_GROUP_ASSOCIATE);
        if (config_.primary_assoc_mode == 1)
        {
            // Global LAPJV: single cost matrix and solve over all candidates.
            if (tracklet_pool.empty())
            {
                det_high_remaining = det_high;
                return;
            }

            if (det_high.empty())
            {
                for (auto& t : tracklet_pool)
                {
                    if (t->get_track_state() == TrackState::Tracked)
                        track_remaining.push_back(t);
                }
                det_high_remaining.clear();
                return;
            }

            std::vector<std::vector<int>> matches;
            std::vector<int> u_track, u_det;

            calculate_costs(*high_conf_metric_, tracklet_pool, det_high, main_cost_matrix_);

            solver_->solve(main_cost_matrix_, (int)tracklet_pool.size(), (int)det_high.size(),
                           config_.match_thresh, matches, u_track, u_det);

            for (auto& m : matches)
            {
                auto& track = tracklet_pool[m[0]];
                auto& det = det_high[m[1]];

                if (track->get_track_state() == TrackState::Tracked)
                {
                    track->update(*det, frame_id_);
                    activated_tracklets.push_back(track);
                }
                else
                {
                    track->re_activate(*det, frame_id_);
                    refind_tracklets.push_back(track);
                    SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_RECOVERED);
                    SUSHITRACK_LOG_DEBUG(
                        K_TRACKING_LOG_CATEGORY,
                        "Frame {}: track {} recovered from Lost state (Global LAPJV).", frame_id_,
                        track->get_track_id());
                }
            }

            for (int idx : u_track)
            {
                if (tracklet_pool[idx]->get_track_state() == TrackState::Tracked)
                {
                    track_remaining.push_back(tracklet_pool[idx]);
                }
            }

            det_high_remaining.clear();
            det_high_remaining.reserve(u_det.size());
            for (int idx : u_det)
            {
                det_high_remaining.push_back(det_high[idx]);
            }
            return;
        }

        // Age-cascade matching mode 0.
        det_high_remaining = det_high;

        std::map<size_t, std::vector<TrackletPtr>> tracks_by_age;
        for (auto& t : tracklet_pool)
        {
            size_t age = frame_id_ - t->get_frame_id();
            tracks_by_age[age].push_back(t);
        }

        for (auto const& [age, track_group] : tracks_by_age)
        {
            if (det_high_remaining.empty())
            {
                for (auto& t : track_group)
                {
                    if (t->get_track_state() == TrackState::Tracked)
                        track_remaining.push_back(t);
                }
                continue;
            }

            std::vector<std::vector<int>> matches;
            std::vector<int> u_track, u_det;

            calculate_costs(*high_conf_metric_, track_group, det_high_remaining,
                            main_cost_matrix_);

            solver_->solve(main_cost_matrix_, (int)track_group.size(),
                           (int)det_high_remaining.size(), config_.match_thresh, matches, u_track,
                           u_det);

            std::vector<TrackletPtr> next_det_remaining;
            std::set<size_t> matched_det_indices;

            for (auto& m : matches)
            {
                auto& track = track_group[m[0]];
                auto& det = det_high_remaining[m[1]];

                if (track->get_track_state() == TrackState::Tracked)
                {
                    track->update(*det, frame_id_);
                    activated_tracklets.push_back(track);
                }
                else
                {
                    track->re_activate(*det, frame_id_);
                    refind_tracklets.push_back(track);
                    SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_RECOVERED);
                    SUSHITRACK_LOG_DEBUG(
                        K_TRACKING_LOG_CATEGORY,
                        "Frame {}: track {} recovered from Lost state (High-conf cascade, "
                        "age={}).",
                        frame_id_, track->get_track_id(), age);
                }
                matched_det_indices.insert(static_cast<size_t>(m[1]));
            }

            for (int idx : u_track)
            {
                if (track_group[idx]->get_track_state() == TrackState::Tracked)
                {
                    track_remaining.push_back(track_group[idx]);
                }
            }

            for (size_t i = 0; i < det_high_remaining.size(); ++i)
            {
                if (matched_det_indices.find(i) == matched_det_indices.end())
                {
                    next_det_remaining.push_back(det_high_remaining[i]);
                }
            }
            det_high_remaining = next_det_remaining;
        }
    }

    /**
     * @brief Associates unmatched tracks with low-confidence detections.
     * @param track_remaining Tracks remaining after high-confidence matching.
     * @param det_low Low-confidence observations.
     * @param dt Time interval of current frame forwarded to mark_as_lost.
     */
    void Tracker::match_low_confidence(std::vector<TrackletPtr>& track_remaining,
                                       std::vector<TrackletPtr>& det_low,
                                       std::vector<TrackletPtr>& activated_tracklets,
                                       std::vector<TrackletPtr>& lost_tracklets_curr,
                                       std::vector<TrackletPtr>& det_low_remaining, float dt)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_MATCH_LOW, Keys::K_GROUP_ASSOCIATE);
        std::vector<std::vector<int>> matches_iou;
        std::vector<int> u_track_iou, u_det_iou;

        calculate_costs(*low_conf_metric_, track_remaining, det_low, iou_cost_matrix_);

        solver_->solve(iou_cost_matrix_, (int)track_remaining.size(), (int)det_low.size(),
                       config_.iou_match_thresh, matches_iou, u_track_iou, u_det_iou);

        for (auto& m : matches_iou)
        {
            auto& track = track_remaining[m[0]];
            auto& det = det_low[m[1]];
            if (track->get_track_state() == TrackState::Tracked)
            {
                track->update(*det, frame_id_, false);
                activated_tracklets.push_back(track);
            }
        }

        for (int idx : u_track_iou)
        {
            auto& track = track_remaining[idx];
            if (track->get_track_state() != TrackState::Lost)
            {
                track->mark_as_lost(dt);

                lost_tracklets_curr.push_back(track);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_LOST);
                SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY, "Frame {}: track {} marked as Lost.",
                                     frame_id_, track->get_track_id());
            }
        }

        for (int idx : u_det_iou)
        {
            det_low_remaining.push_back(det_low[idx]);
        }
    }

    /**
     * @brief Recovers lost tracks using visual feature similarity.
     * @param lost_tracks Collection of tracklets currently in the Lost state.
     * @param det_remaining Collection of unmatched high-confidence detections.
     */
    void Tracker::match_lost_recovery(std::vector<TrackletPtr>& lost_tracks,
                                      std::vector<TrackletPtr>& det_remaining,
                                      std::vector<TrackletPtr>& activated_tracklets,
                                      std::vector<TrackletPtr>& det_final_remaining)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_LOST_RECOVERY, Keys::K_GROUP_ASSOCIATE);
        det_final_remaining = det_remaining;

        if (lost_tracks.empty() || det_final_remaining.empty())
        {
            return;
        }

        std::map<size_t, std::vector<TrackletPtr>> tracks_by_age;
        for (auto& t : lost_tracks)
        {
            size_t age = frame_id_ - t->get_frame_id();
            tracks_by_age[age].push_back(t);
        }

        for (auto const& [age, track_group] : tracks_by_age)
        {
            if (det_final_remaining.empty())
            {
                break;
            }

            std::vector<std::vector<int>> matches;
            std::vector<int> u_lost, u_det;

            calculate_costs(*lost_recovery_metric_, track_group, det_final_remaining,
                            main_cost_matrix_);

            solver_->solve(main_cost_matrix_, (int)track_group.size(),
                           (int)det_final_remaining.size(), config_.reid_recovery_thresh, matches,
                           u_lost, u_det);

            std::vector<TrackletPtr> next_det_remaining;
            std::set<size_t> matched_det_indices;

            for (auto& m : matches)
            {
                auto& track = track_group[m[0]];
                auto& det = det_final_remaining[m[1]];

                track->re_activate(*det, frame_id_);
                activated_tracklets.push_back(track);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_RECOVERED);
                SUSHITRACK_LOG_DEBUG(
                    K_TRACKING_LOG_CATEGORY,
                    "Frame {}: track {} recovered from Lost state (Visual Recovery, age={}).",
                    frame_id_, track->get_track_id(), age);
                matched_det_indices.insert(static_cast<size_t>(m[1]));
            }

            for (size_t i = 0; i < det_final_remaining.size(); ++i)
            {
                if (matched_det_indices.find(i) == matched_det_indices.end())
                {
                    next_det_remaining.push_back(det_final_remaining[i]);
                }
            }
            det_final_remaining = next_det_remaining;
        }
    }

    /**
     * @brief Recovers lost tracks whose last observed box a remaining detection overlaps.
     * @param tracklet_pool Tracks of the frame; only those still Lost take part.
     * @param det_remaining Unmatched detections; the matched ones are taken out.
     * @param refind_tracklets Output list the recovered tracks are added to.
     */
    void Tracker::match_last_observation(const std::vector<TrackletPtr>& tracklet_pool,
                                         std::vector<TrackletPtr>& det_remaining,
                                         std::vector<TrackletPtr>& refind_tracklets)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_OBSERVATION_RECOVERY, Keys::K_GROUP_ASSOCIATE);
        std::vector<TrackletPtr> lost_tracks;
        std::copy_if(tracklet_pool.begin(), tracklet_pool.end(), std::back_inserter(lost_tracks),
                     [](const TrackletPtr& track)
                     {
                         return track->get_track_state() == TrackState::Lost;
                     });
        if (lost_tracks.empty() || det_remaining.empty())
            return;

        calculate_costs(*observation_recovery_metric_, lost_tracks, det_remaining,
                        iou_cost_matrix_);
        std::vector<std::vector<int>> matches;
        std::vector<int> unmatched_tracks, unmatched_detections;
        solver_->solve(iou_cost_matrix_, static_cast<int>(lost_tracks.size()),
                       static_cast<int>(det_remaining.size()),
                       config_.observation_recovery_thresh, matches, unmatched_tracks,
                       unmatched_detections);

        for (const auto& match : matches)
        {
            const TrackletPtr& track = lost_tracks[static_cast<size_t>(match[0])];
            track->re_activate(*det_remaining[static_cast<size_t>(match[1])], frame_id_);
            refind_tracklets.push_back(track);
            SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_RECOVERED);
            SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                 "Frame {}: track {} recovered at its last observed box.",
                                 frame_id_, track->get_track_id());
        }

        std::vector<TrackletPtr> still_unmatched;
        still_unmatched.reserve(unmatched_detections.size());
        for (const int index : unmatched_detections)
            still_unmatched.push_back(det_remaining[static_cast<size_t>(index)]);
        det_remaining.swap(still_unmatched);
    }

    /**
     * @brief Processes association and lifecycle for unconfirmed tentative tracks.
     * @param tentative_tracks Predicted tentative tracklets for this frame.
     * @param det_high_remaining Unclaimed high-confidence detections.
     * @param det_low_remaining Unclaimed low-confidence detections.
     */
    void Tracker::match_tentative(std::vector<TrackletPtr>& tentative_tracks,
                                  std::vector<TrackletPtr>& det_high_remaining,
                                  std::vector<TrackletPtr>& det_low_remaining,
                                  std::vector<TrackletPtr>& activated_tracklets,
                                  std::vector<TrackletPtr>& tentative_next,
                                  std::vector<TrackletPtr>& removed_tentative_curr,
                                  std::vector<TrackletPtr>& det_for_new_init)
    {
        auto get_dynamic_hits = [&](float score) -> int
        {
            if (score >= config_.tentative_fast_thresh)
                return config_.tentative_fast_hits;
            if (score >= config_.high_thresh)
                return config_.tentative_confirm_hits;
            if (score >= config_.tentative_slow_thresh)
                return config_.tentative_confirm_hits + config_.tentative_slow_hits_offset;
            return config_.tentative_confirm_hits + config_.tentative_vslow_hits_offset;
        };

        std::vector<std::vector<int>> matches_high;
        std::vector<int> u_tent_high, u_det_high;

        calculate_costs(*tentative_metric_, tentative_tracks, det_high_remaining,
                        iou_cost_matrix_);

        solver_->solve(iou_cost_matrix_, (int)tentative_tracks.size(),
                       (int)det_high_remaining.size(), config_.tentative_match_thresh, matches_high,
                       u_tent_high, u_det_high);

        for (auto& m : matches_high)
        {
            auto& t = tentative_tracks[m[0]];
            auto& d = det_high_remaining[m[1]];

            // Defer activation until dynamic hit threshold is met to prevent unvalidated output.
            t->update(*d, frame_id_, /*update_features=*/true, /*keep_state=*/true);

            int required_hits = get_dynamic_hits(t->get_smooth_score());

            if (t->get_consecutive_hits() >= required_hits)
            {
                t->confirm(frame_id_, t->get_track_id());
                activated_tracklets.push_back(t);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_CONFIRMED);
                SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                     "Frame {}: tentative track {} confirmed.", frame_id_,
                                     t->get_track_id());
            }
            else
            {
                tentative_next.push_back(t);
            }
        }

        for (int idx : u_det_high)
        {
            det_for_new_init.push_back(det_high_remaining[idx]);
        }

        std::vector<TrackletPtr> tentative_remaining;
        tentative_remaining.reserve(u_tent_high.size());
        for (int idx : u_tent_high)
        {
            tentative_remaining.push_back(tentative_tracks[idx]);
        }

        std::vector<std::vector<int>> matches_low;
        std::vector<int> u_tent_low, u_det_low;

        calculate_costs(*tentative_metric_, tentative_remaining, det_low_remaining,
                        iou_cost_matrix_);

        solver_->solve(iou_cost_matrix_, (int)tentative_remaining.size(),
                       (int)det_low_remaining.size(), config_.tentative_match_thresh, matches_low,
                       u_tent_low, u_det_low);

        for (auto& m : matches_low)
        {
            auto& t = tentative_remaining[m[0]];
            auto& d = det_low_remaining[m[1]];

            t->update(*d, frame_id_, /*update_features=*/false, /*keep_state=*/true);

            int required_hits = get_dynamic_hits(t->get_smooth_score());

            if (t->get_consecutive_hits() >= required_hits)
            {
                t->confirm(frame_id_, t->get_track_id());
                activated_tracklets.push_back(t);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_CONFIRMED);
                SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                     "Frame {}: tentative track {} confirmed.", frame_id_,
                                     t->get_track_id());
            }
            else
            {
                tentative_next.push_back(t);
            }
        }

        for (int idx : u_tent_low)
        {
            auto& t = tentative_remaining[idx];

            const bool aged_out =
                config_.time_aware
                    ? t->get_accumulated_lost_time() > config_.tentative_max_age_seconds
                    : t->get_frames_since_observation() > config_.tentative_max_miss_frames;

            if (aged_out)
            {
                t->mark_as_removed();
                removed_tentative_curr.push_back(t);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_REMOVED);
                if (config_.time_aware)
                    SUSHITRACK_LOG_DEBUG(
                        K_TRACKING_LOG_CATEGORY,
                        "Frame {}: tentative track {} aged out (lost={}s, limit={}s).", frame_id_,
                        t->get_track_id(), SushiLog::fixed(t->get_accumulated_lost_time(), 3),
                        SushiLog::fixed(config_.tentative_max_age_seconds, 3));
                else
                    SUSHITRACK_LOG_DEBUG(
                        K_TRACKING_LOG_CATEGORY,
                        "Frame {}: tentative track {} aged out (misses={}, limit={}).", frame_id_,
                        t->get_track_id(), t->get_frames_since_observation(),
                        config_.tentative_max_miss_frames);
            }
            else
            {
                t->reset_consecutive_hits();
                tentative_next.push_back(t);
            }
        }
    }

    /**
     * @brief Initializes new tentative tracks from unclaimed high-confidence detections.
     * @param det_high_remaining Qualifying detections for initiation.
     * @param tentative_curr Output collection for newly created tentative tracklets.
     */
    void Tracker::initialize_tentative(const std::vector<TrackletPtr>& det_high_remaining,
                                       std::vector<TrackletPtr>& tentative_curr)
    {
        for (auto& det : det_high_remaining)
        {
            if (det->get_score() < config_.high_thresh)
                continue;

            size_t initial_id = ++track_id_count_;

            det->activate_tentative(create_kalman_filter(), frame_id_, initial_id);
            tentative_curr.push_back(det);
            SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                 "Frame {}: initialized new tentative track {}.", frame_id_,
                                 initial_id);
        }
    }

    /**
     * @brief Suppresses new-track detections that duplicate a confirmed track.
     * @param det_for_new_init In/out collection of detections eligible for initiation.
     * @param confirmed Confirmed tracked tracklets to test overlap against.
     */
    void Tracker::suppress_overlapping_inits(std::vector<TrackletPtr>& det_for_new_init,
                                             const std::vector<TrackletPtr>& confirmed) const
    {
        if (confirmed.empty() || det_for_new_init.empty())
            return;

        std::vector<TrackletPtr> kept;
        kept.reserve(det_for_new_init.size());
        for (auto& det : det_for_new_init)
        {
            bool overlaps = false;
            for (const auto& trk : confirmed)
            {
                if (iou(det->get_rect(), trk->get_rect()) > config_.tentative_init_suppress_iou)
                {
                    overlaps = true;
                    SUSHITRACK_LOG_DEBUG(
                        K_TRACKING_LOG_CATEGORY,
                        "Frame {}: suppressed new tentative overlapping confirmed track {}.",
                        frame_id_, trk->get_track_id());
                    break;
                }
            }
            if (!overlaps)
                kept.push_back(det);
        }
        det_for_new_init.swap(kept);
    }

    /**
     * @brief Associates and promotes unconfirmed tracks in non-tentative mode.
     * @param non_active_tracklets Tracks awaiting confirmation threshold.
     * @param det_high_remaining Unclaimed high-confidence detections.
     */
    void Tracker::match_unconfirmed(std::vector<TrackletPtr>& non_active_tracklets,
                                    std::vector<TrackletPtr>& det_high_remaining,
                                    std::vector<TrackletPtr>& activated_tracklets,
                                    std::vector<TrackletPtr>& removed_tracklets_curr)
    {
        std::vector<std::vector<int>> matches;
        std::vector<int> u_unconfirmed, u_det;

        calculate_costs(*tentative_metric_, non_active_tracklets, det_high_remaining,
                        iou_cost_matrix_);

        solver_->solve(iou_cost_matrix_, (int)non_active_tracklets.size(),
                       (int)det_high_remaining.size(), config_.unconfirmed_iou_thresh, matches,
                       u_unconfirmed, u_det);

        for (auto& m : matches)
        {
            auto& track = non_active_tracklets[m[0]];
            auto& det = det_high_remaining[m[1]];

            track->update(*det, frame_id_);

            activated_tracklets.push_back(track);
            SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_CONFIRMED);
            SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                 "Frame {}: unconfirmed track {} updated.", frame_id_,
                                 track->get_track_id());
        }

        for (int idx : u_unconfirmed)
        {
            auto& track = non_active_tracklets[idx];
            track->mark_as_removed();
            removed_tracklets_curr.push_back(track);
            SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_REMOVED);
            SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY,
                                 "Frame {}: unconfirmed track {} aged out and removed.",
                                 frame_id_, track->get_track_id());
        }

        for (int idx : u_det)
        {
            auto& track = det_high_remaining[idx];
            if (track->get_score() < config_.high_thresh)
                continue;

            size_t initial_id = ++track_id_count_;
            track->activate(create_kalman_filter(), frame_id_, initial_id);
            activated_tracklets.push_back(track);
            SUSHITRACK_LOG_DEBUG(K_TRACKING_LOG_CATEGORY, "Frame {}: new track {} activated.",
                                 frame_id_, initial_id);
        }
    }

    /**
     * @brief Removes lost tracks that have exceeded their maximum age.
     * @param removed_tracklets_curr Output collection for expired tracklets.
     */
    void Tracker::cleanup_lost(std::vector<TrackletPtr>& removed_tracklets_curr)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_CLEANUP_LOST, Keys::K_GROUP_TRACK);
        for (auto& s : lost_tracklets_)
        {
            float buffer_scale = 1.0f;
            if (s->imm_active())
            {
                switch (s->get_last_seen_state())
                {
                    case KinematicState::Stationary: buffer_scale = 1.5f; break;
                    case KinematicState::Maneuvering: buffer_scale = 1.2f; break;
                    case KinematicState::Cruising:
                    case KinematicState::Coasting:
                    default: buffer_scale = 1.0f; break;
                }
            }

            const int scaled_buffer =
                std::max(1, static_cast<int>(std::round(static_cast<float>(config_.track_buffer) *
                                                        buffer_scale)));

            const float accumulated = config_.time_aware
                                          ? s->get_accumulated_lost_time()
                                          : static_cast<float>(frame_id_ - s->get_frame_id());

            if (timing_policy_->is_expired(accumulated, scaled_buffer))
            {
                s->mark_as_removed();
                removed_tracklets_curr.push_back(s);
                SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_REMOVED);
                SUSHITRACK_LOG_DEBUG(
                    K_TRACKING_LOG_CATEGORY,
                    "Frame {}: track {} expired after being lost for {} seconds (scaled "
                    "buffer={}).",
                    frame_id_, s->get_track_id(), SushiLog::fixed(accumulated, 2), scaled_buffer);
            }
        }
    }

    /**
     * @brief Finalizes the internal state lists of tracked, lost, and removed tracks.
     * @param activated_tracklets Updated tracked tracklets for the current frame.
     * @param refind_tracklets Recovered lost tracklets.
     */
    void Tracker::finalize_lists(const std::vector<TrackletPtr>& activated_tracklets,
                                 const std::vector<TrackletPtr>& refind_tracklets,
                                 const std::vector<TrackletPtr>& lost_tracklets_curr,
                                 const std::vector<TrackletPtr>& removed_tracklets_curr)
    {
        SUSHITRACK_ZONE(Keys::K_ZONE_FINALIZE, Keys::K_GROUP_TRACK);
        tracked_tracklets_ = joint_tracklets(activated_tracklets, refind_tracklets);

        std::vector<TrackletPtr> new_lost;
        for (auto& s : lost_tracklets_)
        {
            if (s->get_track_state() == TrackState::Lost)
            {
                new_lost.push_back(s);
            }
        }
        // A Lost track that stays unmatched is in both lists; merge them so it appears once.
        new_lost = joint_tracklets(new_lost, lost_tracklets_curr);

        lost_tracklets_ = sub_tracklets(new_lost, tracked_tracklets_);
        lost_tracklets_ = sub_tracklets(lost_tracklets_, removed_tracklets_curr);

        std::vector<TrackletPtr> ts_out, ls_out;
        remove_duplicate_tracklets(tracked_tracklets_, lost_tracklets_, ts_out, ls_out);
        tracked_tracklets_ = ts_out;
        lost_tracklets_ = ls_out;
    }

    /**
     * @brief Retrieves all tracklets managed by the tracker across all lifecycle states.
     * @return Collection of managed tracklets (Tracked, Lost, Tentative).
     */
    std::vector<Tracker::TrackletPtr> Tracker::get_tracks() const
    {
        std::vector<TrackletPtr> output;
        output.reserve(tracked_tracklets_.size() + lost_tracklets_.size() +
                       tentative_tracklets_.size());

        output.insert(output.end(), tracked_tracklets_.begin(), tracked_tracklets_.end());
        output.insert(output.end(), lost_tracklets_.begin(), lost_tracklets_.end());
        output.insert(output.end(), tentative_tracklets_.begin(), tentative_tracklets_.end());

        return output;
    }

    /**
     * @brief Merges two tracklet collections while ensuring element uniqueness.
     * @param a First tracklet collection.
     * @param b Second tracklet collection.
     * @return Merged unique collection of tracklets.
     */
    std::vector<Tracker::TrackletPtr>
    Tracker::joint_tracklets(const std::vector<TrackletPtr>& __restrict a,
                             const std::vector<TrackletPtr>& __restrict b) const
    {
        current_visit_id_++;
        std::vector<TrackletPtr> res;
        res.reserve(a.size() + b.size());

        for (const auto& t : a)
        {
            t->visit_id_ = current_visit_id_;
            res.push_back(t);
        }
        for (const auto& t : b)
        {
            if (t->visit_id_ != current_visit_id_)
            {
                t->visit_id_ = current_visit_id_;
                res.push_back(t);
            }
        }
        return res;
    }

    /**
     * @brief Subtracts one tracklet collection from another.
     * @param a Source tracklet collection.
     * @param b Collection containing elements to be removed from the source.
     * @return Resulting collection after subtraction.
     */
    std::vector<Tracker::TrackletPtr>
    Tracker::sub_tracklets(const std::vector<TrackletPtr>& __restrict a,
                           const std::vector<TrackletPtr>& __restrict b) const
    {
        current_visit_id_++;
        for (const auto& t : b)
        {
            t->visit_id_ = current_visit_id_;
        }

        std::vector<TrackletPtr> res;
        res.reserve(a.size());
        for (const auto& t : a)
        {
            if (t->visit_id_ != current_visit_id_)
            {
                res.push_back(t);
            }
        }
        return res;
    }

    /**
     * @brief Eliminates redundant tracklets based on spatial overlap thresholds.
     * @param a First collection of candidate tracklets.
     * @param b Second collection of candidate tracklets.
     */
    void Tracker::remove_duplicate_tracklets(const std::vector<TrackletPtr>& __restrict a,
                                             const std::vector<TrackletPtr>& __restrict b,
                                             std::vector<TrackletPtr>& __restrict a_res,
                                             std::vector<TrackletPtr>& __restrict b_res) const
    {
        calculate_costs(*duplicate_metric_, a, b, iou_cost_matrix_);

        std::vector<bool> a_dup(a.size(), false), b_dup(b.size(), false);
        for (size_t i = 0; i < a.size(); ++i)
        {
            for (size_t j = 0; j < b.size(); ++j)
            {
                if (iou_cost_matrix_(i, j) < config_.duplicate_iou_thresh)
                {
                    const int ta = (int)(a[i]->get_frame_id() - a[i]->get_start_frame_id());
                    const int tb = (int)(b[j]->get_frame_id() - b[j]->get_start_frame_id());
                    const bool drops_second = ta > tb;
                    const std::vector<bool>& dropped = drops_second ? b_dup : a_dup;
                    const size_t dropped_index = drops_second ? j : i;
                    if (!dropped[dropped_index])
                    {
                        const TrackletPtr& dropped_track =
                            drops_second ? b[dropped_index] : a[dropped_index];
                        const TrackletPtr& kept_track = drops_second ? a[i] : b[j];
                        SUSHITRACK_INSTANT(Keys::K_INSTANT_TRACK_REMOVED);
                        SUSHITRACK_LOG_DEBUG(
                            K_TRACKING_LOG_CATEGORY,
                            "Frame {}: track {} dropped as a duplicate of track {}.", frame_id_,
                            dropped_track->get_track_id(), kept_track->get_track_id());
                    }
                    if (drops_second)
                        b_dup[j] = true;
                    else
                        a_dup[i] = true;
                }
            }
        }

        a_res.clear();
        b_res.clear();
        for (size_t i = 0; i < a.size(); i++)
        {
            if (!a_dup[i])
                a_res.push_back(a[i]);
        }
        for (size_t j = 0; j < b.size(); j++)
        {
            if (!b_dup[j])
                b_res.push_back(b[j]);
        }
    }

} // namespace SushiTrack
