/**************************************************************************/
/* frame_view.hpp                                                         */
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
 * @file frame_view.hpp
 * @brief Declares PixelFormat, FrameView and Frame without any OpenCV or SushiAI dependency.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace SushiTrack::Inference
{
    /** @brief Channel order of an 8-bit 3-channel image frame. */
    enum class PixelFormat : std::uint8_t
    {
        Rgb8 = 0, /**< Red, green, blue bytes per pixel. */
        Bgr8 = 1, /**< Blue, green, red bytes per pixel. */
    };

    /** @brief Non-owning view over an 8-bit HWC image frame with arbitrary row stride. */
    struct FrameView
    {
        const std::uint8_t* data = nullptr;     /**< Pointer to row 0, byte 0. */
        std::int32_t width = 0;                 /**< Width in pixels. */
        std::int32_t height = 0;                /**< Height in pixels. */
        std::int32_t channels = 3;              /**< Channels per pixel. */
        std::size_t row_stride_bytes = 0;       /**< Bytes between row starts; 0 means packed. */
        PixelFormat format = PixelFormat::Bgr8; /**< Channel order. */

        /** @brief Returns row_stride_bytes when non-zero, otherwise width * channels. */
        [[nodiscard]] constexpr std::size_t effective_stride() const noexcept
        {
            return row_stride_bytes != 0
                       ? row_stride_bytes
                       : static_cast<std::size_t>(width) * static_cast<std::size_t>(channels);
        }
    };

    /** @brief Owns one decoded video or image-sequence frame. */
    struct Frame
    {
        int frame_id = 0;                       /**< 1-based frame index. */
        std::int32_t width = 0;                 /**< Width in pixels. */
        std::int32_t height = 0;                /**< Height in pixels. */
        std::int32_t channels = 3;              /**< Channels per pixel. */
        std::size_t row_stride_bytes = 0;       /**< Bytes between row starts; 0 means packed. */
        PixelFormat format = PixelFormat::Bgr8; /**< Channel order. */
        std::vector<std::uint8_t> pixels;       /**< Owned pixel bytes. */

        /** @brief Returns a non-owning FrameView over pixels. */
        [[nodiscard]] FrameView view() const noexcept
        {
            return FrameView{pixels.empty() ? nullptr : pixels.data(), width, height, channels,
                             row_stride_bytes, format};
        }
    };

} // namespace SushiTrack::Inference
