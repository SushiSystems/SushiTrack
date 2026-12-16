/**************************************************************************/
/* image_sequence_source.hpp                                              */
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
 * @file image_sequence_source.hpp
 * @brief Declares ImageSequenceSource reading MOT/DanceTrack image folders via OpenCV.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

#include <core/frame_source.hpp>

namespace SushiTrack::Inference
{
    /** @brief Reads naturally sorted image frames from a folder or MOT sequence root. */
    class ImageSequenceSource final : public FrameSource
    {
        public:
            /**
             * @brief Opens @p folder (reading optional `seqinfo.ini` for `imDir`, `imExt`,
             *        `frameRate`) and indexes all matching image files.
             * @throws std::runtime_error When the folder holds no readable images.
             */
            explicit ImageSequenceSource(const std::filesystem::path& folder);

            /** @brief Decodes the next image into @p out. */
            [[nodiscard]] bool next(Frame& out) override;

            /** @brief Returns sequence FPS from `seqinfo.ini`, or 30 by default. */
            [[nodiscard]] int fps() const noexcept override { return fps_; }

            /** @brief Returns width of the first frame in pixels. */
            [[nodiscard]] int width() const noexcept override { return width_; }

            /** @brief Returns height of the first frame in pixels. */
            [[nodiscard]] int height() const noexcept override { return height_; }

            /** @brief Returns the number of indexed frames. */
            [[nodiscard]] int total_frames() const noexcept override
            {
                return static_cast<int>(files_.size());
            }

        private:
            std::vector<std::filesystem::path> files_; /**< Sorted frame paths. */
            std::size_t index_ = 0;                    /**< Next file index. */
            int fps_ = 30;                             /**< Sequence frame rate. */
            int width_ = 0;                            /**< Width probed from first frame. */
            int height_ = 0;                           /**< Height probed from first frame. */
    };

} // namespace SushiTrack::Inference
