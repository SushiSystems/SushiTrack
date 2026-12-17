/**************************************************************************/
/* kalman_filter.cpp                                                      */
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
 * @file kalman_filter.cpp
 * @brief Implements linear Kalman filter and noise scale adaptive variants.
 * @author Mustafa Garip
 */

#include <SushiTrack/filtering/kalman_filter.hpp>

#include <cmath>
#include <cstddef>

#include <SushiTrack/filtering/filtering_log_category.hpp>
#include <SushiTrack/filtering/kalman_filter_registry.hpp>
#include <SushiTrack/filtering/nsa_kalman_filter.hpp>
#include <SushiTrack/logging/logger.hpp>

#include <filtering/covariance_conditioning.hpp>

namespace SushiTrack
{
    static KalmanFilterRegistrar<KalmanFilter> reg_kf(0);
    using StateMean = KalmanTypes::StateMean;
    using StateCov = KalmanTypes::StateCov;
    using DetectBox = KalmanTypes::DetectBox;
    using StateHMean = Eigen::Matrix<float, 1, 4, Eigen::RowMajor>;
    using StateHCov = Eigen::Matrix<float, 4, 4, Eigen::RowMajor>;

    namespace
    {
        using InnovationFactor = Eigen::LLT<StateHCov>;

        /** @brief Factors an innovation covariance for @p site, which names the caller. */
        InnovationFactor factor_innovation(const StateHCov& innovation_cov, const char* site)
        {
            return Detail::factor_covariance(innovation_cov, Detail::ConditionedFilter::Kalman,
                                             site);
        }

        /** @brief Returns the squared Mahalanobis distance of @p measurement under @p factor. */
        float squared_distance(const InnovationFactor& factor, const StateHMean& projected_mean,
                               const DetectBox& measurement)
        {
            Eigen::Matrix<float, 4, 1> whitened = (measurement - projected_mean).transpose();
            factor.matrixL().solveInPlace(whitened);
            return whitened.squaredNorm();
        }
    } // namespace

    /**
     * @brief Initializes the Kalman filter with the configured coordinate system.
     * @param enable_xyah Flag for using [center_x, center_y, aspect_ratio, height] format.
     */
    KalmanFilter::KalmanFilter(bool enable_xyah) : enable_xyah_(enable_xyah)
    {

    }

    /**
     * @brief Initiates state mean and covariance from an initial measurement.
     * @param mean Output state mean vector.
     * @param covariance Output state covariance matrix.
     * @param measurement Input observation vector.
     */
    void KalmanFilter::initiate(StateMean& mean, StateCov& covariance, const DetectBox& measurement,
                                float /*score*/)
    {
        mean.block<1, 4>(0, 0) = measurement.block<1, 4>(0, 0);
        mean.block<1, 4>(0, 4) = Eigen::RowVector4f::Zero();

        constexpr float k_pos_init = K_INIT_POSITION_MULT * K_STD_WEIGHT_POSITION;
        constexpr float k_vel_init = K_INIT_VELOCITY_MULT * K_STD_WEIGHT_VELOCITY;

        StateMean std_vec;
        if (enable_xyah_)
        {
            float height = std::max(1e-2f, measurement[3]);
            std_vec(0) = k_pos_init * height;
            std_vec(1) = k_pos_init * height;
            std_vec(2) = 1e-2f;
            std_vec(3) = k_pos_init * height;
            std_vec(4) = k_vel_init * height;
            std_vec(5) = k_vel_init * height;
            std_vec(6) = 1e-5f;
            std_vec(7) = k_vel_init * height;
        }
        else
        {
            float width = std::max(1e-2f, measurement[2]);
            float height = std::max(1e-2f, measurement[3]);
            std_vec(0) = k_pos_init * width;
            std_vec(1) = k_pos_init * height;
            std_vec(2) = k_pos_init * width;
            std_vec(3) = k_pos_init * height;
            std_vec(4) = k_vel_init * width;
            std_vec(5) = k_vel_init * height;
            std_vec(6) = k_vel_init * width;
            std_vec(7) = k_vel_init * height;
        }

        covariance = std_vec.array().square().matrix().asDiagonal();
    }

    /**
     * @brief Propagates the state mean and covariance using the motion model.
     * @param mean Reference to state mean for prediction.
     * @param covariance Reference to state covariance for prediction.
     * @param dt Time interval for prediction.
     */
    void KalmanFilter::predict(StateMean& mean, StateCov& covariance, float dt)
    {
        StateMean std_vec;
        if (enable_xyah_)
        {
            float height = std::max(1e-2f, mean(3));
            std_vec(0) = dynamic_pos_mult_ * K_STD_WEIGHT_POSITION * height * dt;
            std_vec(1) = dynamic_pos_mult_ * K_STD_WEIGHT_POSITION * height * dt;
            std_vec(2) = 1e-2f * dt;
            std_vec(3) = dynamic_size_mult_ * K_STD_WEIGHT_POSITION * height * dt;
            std_vec(4) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * height * dt;
            std_vec(5) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * height * dt;
            std_vec(6) = 1e-5f * dt;
            std_vec(7) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * height * dt;
        }
        else
        {
            float width = std::max(1e-2f, mean(2));
            float height = std::max(1e-2f, mean(3));
            std_vec(0) = dynamic_pos_mult_ * K_STD_WEIGHT_POSITION * width * dt;
            std_vec(1) = dynamic_pos_mult_ * K_STD_WEIGHT_POSITION * height * dt;
            std_vec(2) = dynamic_size_mult_ * K_STD_WEIGHT_POSITION * width * dt;
            std_vec(3) = dynamic_size_mult_ * K_STD_WEIGHT_POSITION * height * dt;
            std_vec(4) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * width * dt;
            std_vec(5) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * height * dt;
            std_vec(6) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * width * dt;
            std_vec(7) = dynamic_vel_mult_ * K_STD_WEIGHT_VELOCITY * height * dt;
        }

        dynamic_pos_mult_ = 1.0f;
        dynamic_size_mult_ = 1.0f;
        dynamic_vel_mult_ = 1.0f;

        // F is [I, dt I; 0, I], so F P F' is one block row addition and one block column addition.
        mean.head<4>() += dt * mean.tail<4>();
        covariance.topRows<4>() += dt * covariance.bottomRows<4>();
        covariance.leftCols<4>() += dt * covariance.rightCols<4>();
        covariance.diagonal() += std_vec.array().square().matrix().transpose();
    }

    /**
     * @brief Performs state correction based on an observation.
     * @param mean Reference to state mean for update.
     * @param covariance Reference to state covariance for update.
     * @param measurement Input observation vector.
     * @param score Detection confidence score.
     */
    void KalmanFilter::update(StateMean& mean, StateCov& covariance, const DetectBox& measurement,
                              float score)
    {
        StateHMean projected_mean;
        StateHCov projected_cov;
        project(projected_mean, projected_cov, mean, covariance, score);
        const DetectBox noise_std = measurement_std(mean, score);
        const InnovationFactor factor = factor_innovation(projected_cov, "update");

        // With S = L L', C = L^-1 R and W = L^-1 B, where B is the position-velocity block.
        Eigen::Matrix<float, 4, 4> noise_root = Eigen::Matrix<float, 4, 4>::Zero();
        noise_root.diagonal() = noise_std.array().square().matrix().transpose();
        const Eigen::Matrix<float, 4, 1> noise = noise_root.diagonal();
        factor.matrixL().solveInPlace(noise_root);
        Eigen::Matrix<float, 4, 4> cross_root = covariance.topRightCorner<4, 4>();
        factor.matrixL().solveInPlace(cross_root);
        Eigen::Matrix<float, 4, 1> whitened = (measurement - projected_mean).transpose();
        factor.matrixL().solveInPlace(whitened);

        mean.head<4>() = measurement;
        mean.head<4>().noalias() -= whitened.transpose() * noise_root;
        mean.tail<4>().noalias() += whitened.transpose() * cross_root;

        // Neither measured block is a difference of terms as large as the prior.
        covariance.topLeftCorner<4, 4>().noalias() = -noise_root.transpose() * noise_root;
        covariance.topLeftCorner<4, 4>().diagonal() += noise;
        covariance.topRightCorner<4, 4>().noalias() = noise_root.transpose() * cross_root;
        covariance.bottomLeftCorner<4, 4>() = covariance.topRightCorner<4, 4>().transpose();
        covariance.bottomRightCorner<4, 4>().noalias() -= cross_root.transpose() * cross_root;
    }

    /**
     * @brief Computes Mahalanobis distance between a state and an observation.
     * @param score Detection score (0.0 = legacy unscaled projection).
     * @return Computed squared Mahalanobis distance.
     */
    float KalmanFilter::mahalanobis_distance(const StateMean& mean, const StateCov& covariance,
                                             const DetectBox& measurement, float score) const
    {
        const bool is_scored = score > 0.0f;

        StateHMean projected_mean;
        StateHCov projected_cov;
        project(projected_mean, projected_cov, mean, covariance, is_scored ? score : 0.0f);

        const InnovationFactor factor =
            factor_innovation(projected_cov, is_scored ? "score-aware gate" : "projection");
        return squared_distance(factor, projected_mean, measurement);
    }

    /**
     * @brief Validates if a measurement lies within the statistical gate.
     * @param chi2_thresh Chi-squared threshold for gating.
     * @param score Detection score for confidence-aware projection.
     * @return True if the measurement is within the gate.
     */
    bool KalmanFilter::is_in_gate(const StateMean& mean, const StateCov& covariance,
                                  const DetectBox& measurement, float chi2_thresh,
                                  float score) const
    {
        return mahalanobis_distance(mean, covariance, measurement, score) <= chi2_thresh;
    }

    /**
     * @brief Computes gating flags for a collection of measurements.
     * @param chi2_thresh Chi-squared threshold for gating.
     * @param scores Optional per-measurement detection scores.
     * @return Collection of boolean flags indicating gate membership.
     */
    std::vector<bool> KalmanFilter::get_gate_flags(const KalmanTypes::StateMean& mean,
                                                   const KalmanTypes::StateCov& covariance,
                                                   const KalmanTypes::DetectBoxVector& measurements,
                                                   float chi2_thresh,
                                                   const std::vector<float>& scores) const
    {
        std::vector<bool> flags;
        flags.reserve(measurements.size());

        StateHMean projected_mean;
        StateHCov projected_cov;

        if (scores.size() == measurements.size())
        {
            // Per-measurement projection so score-scaled noise applies during gating.
            for (size_t i = 0; i < measurements.size(); ++i)
            {
                project(projected_mean, projected_cov, mean, covariance, scores[i]);
                const InnovationFactor factor = factor_innovation(projected_cov, "gate flags");
                flags.push_back(squared_distance(factor, projected_mean, measurements[i]) <=
                                chi2_thresh);
            }
            return flags;
        }

        project(projected_mean, projected_cov, mean, covariance);
        const InnovationFactor factor = factor_innovation(projected_cov, "projection");

        for (const auto& measurement : measurements)
            flags.push_back(squared_distance(factor, projected_mean, measurement) <= chi2_thresh);

        return flags;
    }

    /**
     * @brief Computes squared Mahalanobis distances for a collection of measurements.
     * @param measurements Collection of input observation vectors.
     * @param scores Optional per-measurement detection scores.
     * @return Collection of squared Mahalanobis distances.
     */
    std::vector<float> KalmanFilter::get_gate_sq_distances(
        const KalmanTypes::StateMean& mean, const KalmanTypes::StateCov& covariance,
        const KalmanTypes::DetectBoxVector& measurements, const std::vector<float>& scores) const
    {
        std::vector<float> dists;
        dists.reserve(measurements.size());

        StateHMean projected_mean;
        StateHCov projected_cov;

        if (scores.size() == measurements.size())
        {
            for (size_t i = 0; i < measurements.size(); ++i)
            {
                project(projected_mean, projected_cov, mean, covariance, scores[i]);
                const InnovationFactor factor = factor_innovation(projected_cov, "gate distances");
                dists.push_back(squared_distance(factor, projected_mean, measurements[i]));
            }
            return dists;
        }

        project(projected_mean, projected_cov, mean, covariance);
        const InnovationFactor factor = factor_innovation(projected_cov, "projection");

        for (const auto& measurement : measurements)
            dists.push_back(squared_distance(factor, projected_mean, measurement));

        return dists;
    }

    /**
     * @brief Configures multipliers for process noise adjustment.
     * @param pos_mult Multiplier for position noise.
     * @param size_mult Multiplier for size noise.
     * @param vel_mult Multiplier for velocity noise.
     */
    void KalmanFilter::set_noise_multipliers(float pos_mult, float size_mult, float vel_mult)
    {
        dynamic_pos_mult_ = pos_mult;
        dynamic_size_mult_ = size_mult;
        dynamic_vel_mult_ = vel_mult;
    }

    /** @brief Returns the standard deviation of each measured component at the size of @p mean. */
    DetectBox KalmanFilter::measurement_std(const StateMean& mean, float /*score*/) const
    {
        const float width = std::max(1e-2f, mean(2));
        const float height = std::max(1e-2f, mean(3));

        DetectBox std_vec;
        if (enable_xyah_)
        {
            std_vec << K_STD_WEIGHT_POSITION * height, K_STD_WEIGHT_POSITION * height, 1e-1f,
                K_STD_WEIGHT_POSITION * height;
        }
        else
        {
            std_vec << K_STD_WEIGHT_POSITION * width, K_STD_WEIGHT_POSITION * height,
                K_STD_WEIGHT_POSITION * width, K_STD_WEIGHT_POSITION * height;
        }
        return std_vec;
    }

    /**
     * @brief Projects the state distribution into the measurement space.
     * @param projected_mean Output projected mean vector.
     * @param projected_cov Output projected covariance matrix.
     */
    void KalmanFilter::project(Eigen::Matrix<float, 1, 4, Eigen::RowMajor>& projected_mean,
                               Eigen::Matrix<float, 4, 4, Eigen::RowMajor>& projected_cov,
                               const StateMean& mean, const StateCov& covariance,
                               float score) const
    {
        projected_mean = mean.head<4>();
        projected_cov = covariance.topLeftCorner<4, 4>();
        projected_cov.diagonal() +=
            measurement_std(mean, score).array().square().matrix().transpose();
    }

} // namespace SushiTrack
