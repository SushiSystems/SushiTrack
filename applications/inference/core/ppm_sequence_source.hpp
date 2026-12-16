/**************************************************************************/
/* ppm_sequence_source.hpp                                                */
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
 * @file ppm_sequence_source.hpp
 * @brief Declares PpmSequenceSource, a dependency-free binary PPM (P6) image sequence reader.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

#include <core/frame_source.hpp>

namespace SushiTrack::Inference
{
    /** @brief Reads sorted binary P6 `.ppm` frames from a folder without OpenCV. */
    class PpmSequenceSource final : public FrameSource
    {
        public:
            /**
             * @brief Indexes sorted `.ppm` files under @p dir (or @p dir/img1) and reads FPS.
             * @throws std::runtime_error When no valid P6 `.ppm` frames are found.
             */
            explicit PpmSequenceSource(const std::filesystem::path& dir, int default_fps = 30);

            /** @brief Loads the next PPM frame into @p out in BGR8 order. */
            [[nodiscard]] bool next(Frame& out) override;

            /** @brief Returns sequence FPS (from `seqinfo.ini` when present, else default). */
            [[nodiscard]] int fps() const noexcept override { return fps_; }

            /** @brief Returns frame width in pixels. */
            [[nodiscard]] int width() const noexcept override { return width_; }

            /** @brief Returns frame height in pixels. */
            [[nodiscard]] int height() const noexcept override { return height_; }

            /** @brief Returns total number of indexed PPM frames. */
            [[nodiscard]] int total_frames() const noexcept override
            {
                return static_cast<int>(files_.size());
            }

        private:
            std::vector<std::filesystem::path> files_; /**< Sorted frame paths. */
            std::size_t index_ = 0;                    /**< Next 0-based frame index. */
            int fps_ = 30;                             /**< Sequence frame rate. */
            int width_ = 0;                            /**< Width from first frame header. */
            int height_ = 0;                           /**< Height from first frame header. */
    };

} // namespace SushiTrack::Inference
