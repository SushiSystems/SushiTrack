/**************************************************************************/
/* admissible_groups.hpp                                                  */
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
 * @file admissible_groups.hpp
 * @brief Declares the split of a cost matrix into independent groups of matchable pairs.
 * @author Mustafa Garip
 * @see docs/design/WEAK_CPU/README.md
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiTrack/association/cost_matrix.hpp>

namespace SushiTrack
{
    namespace Detail
    {
        /**
         * @brief Splits the rows and columns of a cost matrix into the connected groups of its
         *        admissible pairs, those whose cost is finite and at most a threshold.
         *
         * No admissible pair joins two groups, so an assignment can be solved group by group.
         */
        class AdmissibleGroups final
        {
            public:
                /** @brief Rebuilds the groups of @p cost for pairs that cost at most @p thresh. */
                void build(const CostMatrix& cost, int n_rows, int n_cols, float thresh);

                /** @brief Returns how many groups the last build found. */
                [[nodiscard]] int count() const
                {
                    return count_;
                }

                /** @brief Returns how many costs of the last build were not finite. */
                [[nodiscard]] int non_finite_count() const
                {
                    return non_finite_count_;
                }

                /** @brief Reports whether @p row takes part in any admissible pair. */
                [[nodiscard]] bool has_admissible_pair(int row) const
                {
                    return row_group_[static_cast<std::size_t>(row)] >= 0;
                }

                /** @brief Returns the ascending row indices of @p group. */
                [[nodiscard]] const int* rows_of(int group) const
                {
                    return rows_.data() + row_offsets_[static_cast<std::size_t>(group)];
                }

                /** @brief Returns how many rows @p group holds. */
                [[nodiscard]] int row_count(int group) const
                {
                    return row_offsets_[static_cast<std::size_t>(group) + 1U] -
                           row_offsets_[static_cast<std::size_t>(group)];
                }

                /** @brief Returns the ascending column indices of @p group. */
                [[nodiscard]] const int* cols_of(int group) const
                {
                    return cols_.data() + col_offsets_[static_cast<std::size_t>(group)];
                }

                /** @brief Returns how many columns @p group holds. */
                [[nodiscard]] int col_count(int group) const
                {
                    return col_offsets_[static_cast<std::size_t>(group) + 1U] -
                           col_offsets_[static_cast<std::size_t>(group)];
                }

            private:
                /** @brief Returns the representative of @p node, halving the path to it. */
                [[nodiscard]] int root_of(int node);

                /** @brief Gives each marked row and column the number of its group. */
                void number_groups(int n_rows, int n_cols);

                /** @brief Fills @p members with the indices of @p group_of, gathered by group. */
                static void gather(const std::vector<int>& group_of, int count,
                                   std::vector<int>& offsets, std::vector<int>& members);

                std::vector<int> parent_;
                std::vector<int> group_of_root_;
                std::vector<int> row_group_;
                std::vector<int> col_group_;
                std::vector<int> row_offsets_;
                std::vector<int> rows_;
                std::vector<int> col_offsets_;
                std::vector<int> cols_;
                int count_ = 0;
                int non_finite_count_ = 0;
        };
    } // namespace Detail
} // namespace SushiTrack
