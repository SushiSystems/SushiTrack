/**************************************************************************/
/* overlap_calculator_factory.hpp                                         */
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
 * @file overlap_calculator_factory.hpp
 * @brief Declares the creation of the overlap cost an iou_type names.
 * @author Mustafa Garip
 */

#pragma once

#include <memory>

#include <SushiTrack/association/cost_calculator.hpp>

namespace SushiTrack
{
    /**
     * @brief Creates the overlap calculator that @p iou_type names.
     * @param max_area_ratio Largest allowed ratio between the areas of a pair.
     * @param iou_plus_one Whether extents count inclusive pixels.
     * @return The calculator, or null when no calculator has that type.
     */
    [[nodiscard]] std::shared_ptr<CostCalculator>
    create_overlap_calculator(int iou_type, float max_area_ratio, bool iou_plus_one);
} // namespace SushiTrack
