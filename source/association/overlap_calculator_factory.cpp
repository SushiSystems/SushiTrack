/**************************************************************************/
/* overlap_calculator_factory.cpp                                         */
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
 * @file overlap_calculator_factory.cpp
 * @brief Defines the table of overlap costs, indexed by iou_type.
 * @author Mustafa Garip
 */

#include <association/overlap_calculator_factory.hpp>

#include <array>
#include <cstddef>
#include <memory>

#include <SushiTrack/association/diou_cost_calculator.hpp>
#include <SushiTrack/association/giou_cost_calculator.hpp>
#include <SushiTrack/association/height_iou_cost_calculator.hpp>
#include <SushiTrack/association/iou_cost_calculator.hpp>
#include <SushiTrack/association/siou_cost_calculator.hpp>

namespace SushiTrack
{
    namespace
    {
        using Creator = std::shared_ptr<CostCalculator> (*)(float, bool);

        /** @brief Creates a calculator of type @p Calculator. */
        template <typename Calculator>
        std::shared_ptr<CostCalculator> create(float max_area_ratio, bool iou_plus_one)
        {
            return std::make_shared<Calculator>(max_area_ratio, iou_plus_one);
        }

        /// @brief The calculators by iou_type; a position is part of the public settings.
        constexpr std::array<Creator, 5> K_CREATORS = {
            &create<IoUCostCalculator>, &create<DIoUCostCalculator>, &create<GIoUCostCalculator>,
            &create<SIoUCostCalculator>, &create<HeightIoUCostCalculator>};
    } // namespace

    /** @brief Creates the overlap calculator that @p iou_type names, or returns null. */
    std::shared_ptr<CostCalculator> create_overlap_calculator(int iou_type, float max_area_ratio,
                                                              bool iou_plus_one)
    {
        if (iou_type < 0 || static_cast<std::size_t>(iou_type) >= K_CREATORS.size())
            return nullptr;
        return K_CREATORS[static_cast<std::size_t>(iou_type)](max_area_ratio, iou_plus_one);
    }
} // namespace SushiTrack
