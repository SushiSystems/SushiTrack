/**************************************************************************/
/* state_predictor.hpp                                                    */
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
 * @file state_predictor.hpp
 * @brief Interface definition for motion models and state estimation.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiTrack/filtering/kalman_types.hpp>

namespace SushiTrack
{
    /**
     * @brief Abstract interface for state estimation and motion modeling.
     */
    class StatePredictor
    {
        public:
            /**
             * @brief Virtual destructor for the interface.
             */
            virtual ~StatePredictor() = default;

            /**
             * @brief Initializes state mean and covariance from an initial observation.
             * @param mean Output state mean vector to be initialized.
             * @param covariance Output state covariance matrix to be initialized.
             * @param measurement Input initial observation vector.
             * @param score Detection confidence score used for noise scaling.
             */
            virtual void initiate(KalmanTypes::StateMean& mean, KalmanTypes::StateCov& covariance,
                                  const KalmanTypes::DetectBox& measurement,
                                  float score = 0.0f) = 0;

            /**
             * @brief Propagates the state distribution to a future timestamp.
             * @param mean State mean vector to be predicted.
             * @param covariance State covariance matrix to be predicted.
             * @param dt Time interval for state propagation.
             */
            virtual void predict(KalmanTypes::StateMean& mean, KalmanTypes::StateCov& covariance,
                                 float dt) = 0;

            /**
             * @brief Corrects predicted state distribution using a new observation.
             * @param mean State mean vector to be updated.
             * @param covariance State covariance matrix to be updated.
             * @param measurement Input observation vector for state refinement.
             * @param score Detection confidence score used for noise scaling.
             */
            virtual void update(KalmanTypes::StateMean& mean, KalmanTypes::StateCov& covariance,
                                const KalmanTypes::DetectBox& measurement, float score = 0.0f) = 0;

            /**
             * @brief Adjusts process noise multipliers for dynamic uncertainty scaling.
             * @param pos_mult Multiplier for position uncertainty.
             * @param size_mult Multiplier for dimension uncertainty.
             * @param vel_mult Multiplier for velocity uncertainty.
             */
            virtual void set_noise_multipliers(float pos_mult, float size_mult, float vel_mult) = 0;

            /**
             * @brief Returns probability that the target is manoeuvring in range [0, 1].
             * @return Maneuver likelihood, or negative sentinel when unavailable.
             */
            [[nodiscard]] virtual float maneuver_probability() const
            {
                return -1.0f;
            }

            /**
             * @brief Returns probability that the target is near-stationary.
             * @return Stationary likelihood, or negative sentinel when unavailable.
             */
            [[nodiscard]] virtual float stationary_probability() const
            {
                return -1.0f;
            }

            /**
             * @brief Snapshots the estimator's internal state into a private buffer.
             */
            virtual void save_checkpoint()
            {

            }

            /**
             * @brief Restores the internal state saved by the last save_checkpoint().
             */
            virtual void restore_checkpoint()
            {

            }
    };

} // namespace SushiTrack
