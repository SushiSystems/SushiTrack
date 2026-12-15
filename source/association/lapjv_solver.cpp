/**************************************************************************/
/* lapjv_solver.cpp                                                       */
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
 * @file lapjv_solver.cpp
 * @brief Implements linear assignment problem solvers for object tracking.
 * @author Mustafa Garip
 */

#include <SushiTrack/association/lapjv_solver.hpp>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include <SushiTrack/association/association_log_category.hpp>
#include <SushiTrack/association/lapjv.hpp>
#include <SushiTrack/logging/log_throttle.hpp>
#include <SushiTrack/logging/logger.hpp>
#include <SushiTrack/profiling/profiler_keys.hpp>
#include <SushiTrack/profiling/profiling.hpp>

#include <association/admissible_groups.hpp>
#include <detection/finite_value.hpp>

namespace SushiTrack
{
    namespace
    {
        /** @brief Stands in for a non-finite cost inside a group. */
        constexpr double K_UNMATCHABLE_COST = 1e4;

        /** @brief Stands in for half the threshold when the caller sets none. */
        constexpr double K_UNLIMITED_HALF_THRESHOLD = 1e6;

        /** @brief Reports whether a pair of cost @p value may be matched under @p thresh. */
        bool is_admissible(float value, float thresh)
        {
            return !is_non_finite(value) && value <= thresh;
        }
    } // namespace

    /**
     * @brief Holds the buffers of one solver and solves one group into them.
     */
    struct LAPJVSolver::Workspace
    {
            Detail::AdmissibleGroups groups;
            std::vector<int> row_match;
            std::vector<char> col_matched;
            std::vector<double> cost_data;
            std::vector<double*> cost_rows;
            std::vector<int> x;
            std::vector<int> y;
            LAPJVWorkspace jonker_volgenant;

            /** @brief Writes the matches of @p group into `row_match`. */
            void match_group(const CostMatrix& cost, int group, float thresh);

            /** @brief Matches the cheapest pair of a group that has one row or one column. */
            void match_cheapest_pair(const CostMatrix& cost, int group, float thresh);

            /** @brief Matches a group of several rows and columns by the extended assignment. */
            void match_by_assignment(const CostMatrix& cost, int group, float thresh);
    };

    void LAPJVSolver::Workspace::match_group(const CostMatrix& cost, int group, float thresh)
    {
        if (groups.row_count(group) == 1 || groups.col_count(group) == 1)
            match_cheapest_pair(cost, group, thresh);
        else
            match_by_assignment(cost, group, thresh);
    }

    void LAPJVSolver::Workspace::match_cheapest_pair(const CostMatrix& cost, int group,
                                                     float thresh)
    {
        const int* rows = groups.rows_of(group);
        const int* cols = groups.cols_of(group);

        int best_row = -1;
        int best_col = -1;
        float best_cost = 0.0f;
        for (int r = 0; r < groups.row_count(group); ++r)
        {
            for (int c = 0; c < groups.col_count(group); ++c)
            {
                const float value = cost(static_cast<std::size_t>(rows[r]),
                                         static_cast<std::size_t>(cols[c]));
                if (!is_admissible(value, thresh))
                    continue;
                if (best_row < 0 || value < best_cost)
                {
                    best_row = rows[r];
                    best_col = cols[c];
                    best_cost = value;
                }
            }
        }

        if (best_row >= 0)
            row_match[static_cast<std::size_t>(best_row)] = best_col;
    }

    void LAPJVSolver::Workspace::match_by_assignment(const CostMatrix& cost, int group,
                                                     float thresh)
    {
        const int* rows = groups.rows_of(group);
        const int* cols = groups.cols_of(group);
        const int group_rows = groups.row_count(group);
        const int group_cols = groups.col_count(group);

        // A dummy cell costs half the threshold, so an unmatched row and column cost the threshold.
        const double unmatched = thresh < std::numeric_limits<float>::max()
                                     ? 0.5 * static_cast<double>(thresh)
                                     : K_UNLIMITED_HALF_THRESHOLD;

        const int n = group_rows + group_cols;
        const auto side = static_cast<std::size_t>(n);
        if (cost_data.size() < side * side)
            cost_data.resize(side * side);
        cost_rows.resize(side);
        x.resize(side);
        y.resize(side);
        for (std::size_t i = 0; i < side; ++i)
            cost_rows[i] = cost_data.data() + i * side;

        for (int r = 0; r < group_rows; ++r)
        {
            double* line = cost_rows[static_cast<std::size_t>(r)];
            for (int c = 0; c < group_cols; ++c)
            {
                const float value = cost(static_cast<std::size_t>(rows[r]),
                                         static_cast<std::size_t>(cols[c]));
                line[c] = is_non_finite(value) ? K_UNMATCHABLE_COST : static_cast<double>(value);
            }
            std::fill(line + group_cols, line + n, unmatched);
        }
        for (int r = group_rows; r < n; ++r)
        {
            double* line = cost_rows[static_cast<std::size_t>(r)];
            std::fill(line, line + group_cols, unmatched);
            std::fill(line + group_cols, line + n, 0.0);
        }

        const int result =
            lapjv_internal(side, cost_rows.data(), x.data(), y.data(), &jonker_volgenant);
        if (result != 0)
        {
            SUSHITRACK_THROW(
                "LAPJV assignment failed - cost matrix may be numerically unstable (result={})",
                result);
        }

        for (int r = 0; r < group_rows; ++r)
        {
            const int c = x[static_cast<std::size_t>(r)];
            if (c < 0 || c >= group_cols)
                continue;
            if (is_admissible(cost(static_cast<std::size_t>(rows[r]),
                                   static_cast<std::size_t>(cols[c])),
                              thresh))
                row_match[static_cast<std::size_t>(rows[r])] = cols[c];
        }
    }

    LAPJVSolver::LAPJVSolver() : workspace_(std::make_unique<Workspace>())
    {

    }

    LAPJVSolver::~LAPJVSolver() = default;

    LAPJVSolver::LAPJVSolver(const LAPJVSolver& /*other*/) : LAPJVSolver()
    {

    }

    LAPJVSolver& LAPJVSolver::operator=(const LAPJVSolver& /*other*/)
    {
        return *this;
    }

    LAPJVSolver::LAPJVSolver(LAPJVSolver&& other) noexcept = default;

    LAPJVSolver& LAPJVSolver::operator=(LAPJVSolver&& other) noexcept = default;

    /**
     * @brief Solves the assignment problem for a given cost matrix and threshold.
     * @param cost Input cost matrix representing association weights.
     * @param thresh Cost threshold for qualifying an assignment.
     */
    void LAPJVSolver::solve(const CostMatrix& __restrict cost, int n_rows, int n_cols, float thresh,
                            std::vector<std::vector<int>>& __restrict matches,
                            std::vector<int>& __restrict a_unmatched,
                            std::vector<int>& __restrict b_unmatched)
    {
        SUSHITRACK_ZONE_FINE(ProfilerKeys::K_ZONE_SOLVE, ProfilerKeys::K_GROUP_ASSOCIATE);
        if (n_rows == 0 || n_cols == 0 || cost.empty())
        {
            if (n_rows > 0 && n_cols > 0)
            {
                SUSHITRACK_LOG_ERROR(K_ASSOCIATION_LOG_CATEGORY,
                                     "Cost matrix is empty for {} x {}; every row and column "
                                     "stays unmatched.",
                                     n_rows, n_cols);
            }
            for (int i = 0; i < n_rows; ++i)
            {
                a_unmatched.push_back(i);
            }
            for (int j = 0; j < n_cols; ++j)
            {
                b_unmatched.push_back(j);
            }
            return;
        }

        Workspace& work = *workspace_;
        work.groups.build(cost, n_rows, n_cols, thresh);

        if (work.groups.non_finite_count() > 0)
        {
            static LogThrottle non_finite_throttle;
            SUSHITRACK_LOG_WARN_LIMITED(K_ASSOCIATION_LOG_CATEGORY, non_finite_throttle,
                                        "Cost matrix of {} x {} holds {} non-finite costs; those "
                                        "pairs stay unmatched.",
                                        n_rows, n_cols, work.groups.non_finite_count());
        }

        SUSHITRACK_LOG_TRACE(K_ASSOCIATION_LOG_CATEGORY, "Problem size: {} x {}, groups: {}", n_rows,
                             n_cols, work.groups.count());

        work.row_match.assign(static_cast<std::size_t>(n_rows), -1);
        work.col_matched.assign(static_cast<std::size_t>(n_cols), 0);
        for (int group = 0; group < work.groups.count(); ++group)
            work.match_group(cost, group, thresh);

        // Rows with no admissible pair come first, then the rows that lost theirs, both ascending.
        for (int i = 0; i < n_rows; ++i)
        {
            if (!work.groups.has_admissible_pair(i))
                a_unmatched.push_back(i);
        }

        for (int i = 0; i < n_rows; ++i)
        {
            if (!work.groups.has_admissible_pair(i))
                continue;

            const int j = work.row_match[static_cast<std::size_t>(i)];
            if (j < 0)
            {
                a_unmatched.push_back(i);
                continue;
            }
            matches.push_back({i, j});
            work.col_matched[static_cast<std::size_t>(j)] = 1;
        }

        for (int j = 0; j < n_cols; ++j)
        {
            if (!work.col_matched[static_cast<std::size_t>(j)])
                b_unmatched.push_back(j);
        }

        SUSHITRACK_LOG_TRACE(K_ASSOCIATION_LOG_CATEGORY, "Assignments found: {}", matches.size());
    }

} // namespace SushiTrack
