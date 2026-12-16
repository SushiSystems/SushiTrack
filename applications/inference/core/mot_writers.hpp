/**************************************************************************/
/* mot_writers.hpp                                                        */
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
 * @file mot_writers.hpp
 * @brief Declares MotDetectionWriterSink and MotPredictionWriterSink.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <fstream>

#include <core/frame_sink.hpp>

namespace SushiTrack::Inference
{
    /** @brief Writes per-frame detections in MOTChallenge `det.txt` format. */
    class MotDetectionWriterSink final : public FrameSink
    {
        public:
            /** @brief Creates parent folders and opens @p path for writing. */
            explicit MotDetectionWriterSink(const std::filesystem::path& path);

            /** @brief Writes one row per detection of @p result. */
            [[nodiscard]] bool on_frame(const FrameResult& result) override;

            /** @brief Flushes the output stream. */
            void finish() override;

        private:
            std::ofstream out_; /**< Output stream for det.txt rows. */
    };

    /** @brief Writes per-frame confirmed tracks in MOTChallenge `pred.txt` format. */
    class MotPredictionWriterSink final : public FrameSink
    {
        public:
            /** @brief Creates parent folders and opens @p path for writing. */
            explicit MotPredictionWriterSink(const std::filesystem::path& path);

            /** @brief Writes one row per track of @p result. */
            [[nodiscard]] bool on_frame(const FrameResult& result) override;

            /** @brief Flushes the output stream. */
            void finish() override;

        private:
            std::ofstream out_; /**< Output stream for pred.txt rows. */
    };

} // namespace SushiTrack::Inference
