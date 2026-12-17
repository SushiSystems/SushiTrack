/**************************************************************************/
/* covariance_conditioning.hpp                                            */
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
 * @file covariance_conditioning.hpp
 * @brief Factors a covariance and records when it had to be regularised first.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <cstdint>

#include <Eigen/Dense>

namespace SushiTrack::Detail
{
    /// @brief Names the filter that regularised a covariance.
    enum class ConditionedFilter : std::uint8_t
    {
        Kalman, /**< The linear Kalman filter. */
        Imm     /**< The interacting multiple model filter. */
    };

    /**
     * @brief Writes a WARN that @p filter regularised a covariance in @p step, at most once per
     *        thousand events of that filter.
     * @param step What was being computed: "update", "projection", "gate", "prediction".
     */
    void report_regularized_covariance(ConditionedFilter filter, const char* step);

    /// @brief Smallest diagonal loading, as a fraction of the largest variance.
    inline constexpr float K_MIN_RELATIVE_LOADING = 1e-6f;

    /// @brief Factor between one diagonal loading and the next.
    inline constexpr float K_LOADING_GROWTH = 10.0f;

    /// @brief Largest variance assumed when a covariance holds none above it.
    inline constexpr float K_MIN_VARIANCE_SCALE = 1e-12f;

    /**
     * @brief Returns the Cholesky factor of @p covariance, loading its diagonal in growing steps
     *        when it is not positive definite.
     * @param step What was being computed, for the record of a regularisation.
     * @pre @p covariance is symmetric and finite.
     */
    template <typename Matrix>
    [[nodiscard]] Eigen::LLT<Matrix> factor_covariance(const Matrix& covariance,
                                                       ConditionedFilter filter, const char* step)
    {
        Eigen::LLT<Matrix> factor(covariance);
        if (factor.info() == Eigen::Success)
            return factor;

        report_regularized_covariance(filter, step);
        const float scale =
            std::max(covariance.diagonal().cwiseAbs().maxCoeff(), K_MIN_VARIANCE_SCALE);

        const float last = 2.0f * static_cast<float>(Matrix::RowsAtCompileTime);
        for (float loading = K_MIN_RELATIVE_LOADING; loading <= last; loading *= K_LOADING_GROWTH)
        {
            Matrix loaded = covariance;
            loaded.diagonal().array() += loading * scale;
            factor.compute(loaded);
            if (factor.info() == Eigen::Success)
                return factor;
        }

        const Matrix isotropic = scale * Matrix::Identity();
        factor.compute(isotropic);
        return factor;
    }
} // namespace SushiTrack::Detail
