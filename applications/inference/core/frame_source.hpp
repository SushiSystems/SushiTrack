/**************************************************************************/
/* frame_source.hpp                                                       */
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
 * @file frame_source.hpp
 * @brief Declares the FrameSource abstraction for videos, cameras and image sequences.
 * @author Mustafa Garip
 */

#pragma once

#include <core/frame_view.hpp>

namespace SushiTrack::Inference
{
    /** @brief Produces decoded 8-bit frames one by one. */
    class FrameSource
    {
        public:
            /** @brief Releases source resources. */
            virtual ~FrameSource() = default;

            /** @brief Reads the next frame into @p out; returns false at end of stream. */
            [[nodiscard]] virtual bool next(Frame& out) = 0;

            /** @brief Returns the stream frame rate in frames per second (positive). */
            [[nodiscard]] virtual int fps() const noexcept = 0;

            /** @brief Returns frame width in pixels. */
            [[nodiscard]] virtual int width() const noexcept = 0;

            /** @brief Returns frame height in pixels. */
            [[nodiscard]] virtual int height() const noexcept = 0;

            /** @brief Returns total frame count, or -1 for live streams. */
            [[nodiscard]] virtual int total_frames() const noexcept = 0;
    };

} // namespace SushiTrack::Inference
