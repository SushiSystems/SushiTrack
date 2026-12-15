/**************************************************************************/
/* lapjv_solver.hpp                                                       */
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
 * @file lapjv_solver.hpp
 * @brief Linear assignment problem solvers for object tracking association.
 * @author Mustafa Garip
 */

#pragma once

#include <limits>
#include <memory>
#include <vector>

#include <SushiTrack/association/assignment_solver.hpp>
#include <SushiTrack/association/cost_matrix.hpp>

namespace SushiTrack
{
    /**
     * @brief Solves the thresholded assignment problem with the Jonker-Volgenant algorithm.
     *
     * Minimizes the sum of the matched costs plus the threshold for every pair left unmatched, so a
     * pair is matched only when it costs at most the threshold. Each connected group of such pairs
     * is solved alone.
     */
    class LAPJVSolver final : public AssignmentSolver
    {
        public:
            /** @brief Creates a solver with an empty workspace. */
            LAPJVSolver();
            ~LAPJVSolver() override;

            /** @brief Creates a solver with a workspace of its own; a solver holds only scratch. */
            LAPJVSolver(const LAPJVSolver& other);
            /** @brief Keeps this solver's workspace; a solver holds only scratch. */
            LAPJVSolver& operator=(const LAPJVSolver& other);
            /** @brief Takes over the workspace of @p other. */
            LAPJVSolver(LAPJVSolver&& other) noexcept;
            /** @brief Takes over the workspace of @p other. */
            LAPJVSolver& operator=(LAPJVSolver&& other) noexcept;

            /**
             * @brief Solves linear assignment problem for a given cost matrix.
             * @param cost Input matrix containing assignment costs.
             * @param thresh Maximum cost threshold for a valid assignment.
             */
            void solve(const CostMatrix& cost, int n_rows, int n_cols, float thresh,
                       std::vector<std::vector<int>>& matches, std::vector<int>& a_unmatched,
                       std::vector<int>& b_unmatched) override;

        private:
            struct Workspace;

            std::unique_ptr<Workspace> workspace_; ///< Buffers reused from call to call.
    };

} // namespace SushiTrack
