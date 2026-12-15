/**************************************************************************/
/* admissible_groups.cpp                                                  */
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
 * @file admissible_groups.cpp
 * @brief Implements the split of a cost matrix into independent groups of matchable pairs.
 * @author Mustafa Garip
 */

#include <association/admissible_groups.hpp>

#include <numeric>

#include <detection/finite_value.hpp>

namespace SushiTrack
{
    namespace Detail
    {
        /**
         * @brief Rebuilds the groups of @p cost for pairs that cost at most @p thresh.
         */
        void AdmissibleGroups::build(const CostMatrix& cost, int n_rows, int n_cols, float thresh)
        {
            parent_.resize(static_cast<std::size_t>(n_rows + n_cols));
            std::iota(parent_.begin(), parent_.end(), 0);
            row_group_.assign(static_cast<std::size_t>(n_rows), -1);
            col_group_.assign(static_cast<std::size_t>(n_cols), -1);
            non_finite_count_ = 0;

            for (int i = 0; i < n_rows; ++i)
            {
                for (int j = 0; j < n_cols; ++j)
                {
                    const float value = cost(static_cast<std::size_t>(i),
                                             static_cast<std::size_t>(j));
                    if (is_non_finite(value))
                    {
                        ++non_finite_count_;
                        continue;
                    }
                    if (value > thresh)
                        continue;

                    row_group_[static_cast<std::size_t>(i)] = 0;
                    col_group_[static_cast<std::size_t>(j)] = 0;
                    const int row_root = root_of(i);
                    parent_[static_cast<std::size_t>(root_of(n_rows + j))] = row_root;
                }
            }

            number_groups(n_rows, n_cols);
            gather(row_group_, count_, row_offsets_, rows_);
            gather(col_group_, count_, col_offsets_, cols_);
        }

        /**
         * @brief Returns the representative of @p node, halving the path to it.
         */
        int AdmissibleGroups::root_of(int node)
        {
            int* parent = parent_.data();
            while (parent[node] != node)
            {
                parent[node] = parent[parent[node]];
                node = parent[node];
            }
            return node;
        }

        /**
         * @brief Gives each marked row and column the number of its group, in row order.
         */
        void AdmissibleGroups::number_groups(int n_rows, int n_cols)
        {
            group_of_root_.assign(parent_.size(), -1);
            count_ = 0;

            for (int i = 0; i < n_rows; ++i)
            {
                int& row_group = row_group_[static_cast<std::size_t>(i)];
                if (row_group < 0)
                    continue;

                int& group = group_of_root_[static_cast<std::size_t>(root_of(i))];
                if (group < 0)
                    group = count_++;
                row_group = group;
            }

            for (int j = 0; j < n_cols; ++j)
            {
                int& col_group = col_group_[static_cast<std::size_t>(j)];
                if (col_group < 0)
                    continue;
                col_group = group_of_root_[static_cast<std::size_t>(root_of(n_rows + j))];
            }
        }

        /**
         * @brief Fills @p members with the indices of @p group_of, gathered by group and ascending
         *        within one, and @p offsets with where each group starts.
         */
        void AdmissibleGroups::gather(const std::vector<int>& group_of, int count,
                                      std::vector<int>& offsets, std::vector<int>& members)
        {
            offsets.assign(static_cast<std::size_t>(count) + 1U, 0);
            for (const int group : group_of)
            {
                if (group >= 0)
                    ++offsets[static_cast<std::size_t>(group) + 1U];
            }
            std::partial_sum(offsets.begin(), offsets.end(), offsets.begin());

            members.resize(static_cast<std::size_t>(offsets.back()));
            for (std::size_t index = 0; index < group_of.size(); ++index)
            {
                const int group = group_of[index];
                if (group >= 0)
                    members[static_cast<std::size_t>(offsets[static_cast<std::size_t>(group)]++)] =
                        static_cast<int>(index);
            }

            // Filling advanced each start to the next group's, so they move back by one place.
            for (std::size_t group = static_cast<std::size_t>(count); group > 0U; --group)
                offsets[group] = offsets[group - 1U];
            offsets[0] = 0;
        }
    } // namespace Detail
} // namespace SushiTrack
