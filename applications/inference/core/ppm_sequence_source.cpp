/**************************************************************************/
/* ppm_sequence_source.cpp                                                */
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
 * @file ppm_sequence_source.cpp
 * @brief Implements PpmSequenceSource for binary P6 PPM image sequences.
 * @author Mustafa Garip
 */

#include <core/ppm_sequence_source.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

#include <mot_sequence.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Reads the next non-comment token from a PNM header stream. */
        bool read_pnm_token(std::istream& in, std::string& token)
        {
            token.clear();
            char ch = '\0';
            while (in.get(ch))
            {
                if (ch == '#')
                {
                    std::string discard;
                    std::getline(in, discard);
                    continue;
                }
                if (!std::isspace(static_cast<unsigned char>(ch)))
                {
                    token.push_back(ch);
                    break;
                }
            }
            if (token.empty())
                return false;
            while (in.get(ch))
            {
                if (std::isspace(static_cast<unsigned char>(ch)))
                    break;
                token.push_back(ch);
            }
            return true;
        }

        /** @brief Parses a P6 PPM header and optionally reads RGB pixels converted to BGR8. */
        bool read_ppm_file(const std::filesystem::path& path, int& width, int& height,
                           std::vector<std::uint8_t>* bgr_out)
        {
            std::ifstream in(path, std::ios::binary);
            if (!in.is_open())
                return false;
            std::string magic;
            std::string w_tok;
            std::string h_tok;
            std::string max_tok;
            if (!read_pnm_token(in, magic) || magic != "P6" || !read_pnm_token(in, w_tok) ||
                !read_pnm_token(in, h_tok) || !read_pnm_token(in, max_tok))
            {
                return false;
            }
            width = std::stoi(w_tok);
            height = std::stoi(h_tok);
            const int max_val = std::stoi(max_tok);
            if (width <= 0 || height <= 0 || max_val != 255)
                return false;
            if (bgr_out == nullptr)
                return true;

            const std::size_t bytes =
                static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3U;
            bgr_out->resize(bytes);
            in.read(reinterpret_cast<char*>(bgr_out->data()), static_cast<std::streamsize>(bytes));
            if (static_cast<std::size_t>(in.gcount()) != bytes)
                return false;
            for (std::size_t i = 0; i < bytes; i += 3U)
                std::swap((*bgr_out)[i], (*bgr_out)[i + 2U]);
            return true;
        }
    } // namespace

    PpmSequenceSource::PpmSequenceSource(const std::filesystem::path& dir, int default_fps)
        : fps_(default_fps > 0 ? default_fps : 30)
    {
        std::filesystem::path img_dir = dir;
        if (std::filesystem::is_directory(dir / "img1"))
            img_dir = dir / "img1";
        if (!std::filesystem::is_directory(img_dir))
            throw std::runtime_error("image sequence directory does not exist: " + dir.string());

        const std::filesystem::path seq_dir =
            (img_dir.filename() == "img1") ? img_dir.parent_path() : dir;
        if (std::filesystem::exists(seq_dir / "seqinfo.ini"))
            fps_ = MOTEngine::read_frame_rate((seq_dir / "seqinfo.ini").string(), fps_);

        for (const auto& entry : std::filesystem::directory_iterator(img_dir))
        {
            if (!entry.is_regular_file())
                continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (ext == ".ppm")
                files_.push_back(entry.path());
        }
        std::sort(files_.begin(), files_.end());
        if (files_.empty())
            throw std::runtime_error("no .ppm frames found in: " + img_dir.string());

        if (!read_ppm_file(files_.front(), width_, height_, nullptr))
            throw std::runtime_error("invalid P6 PPM frame: " + files_.front().string());
    }

    bool PpmSequenceSource::next(Frame& out)
    {
        if (index_ >= files_.size())
            return false;
        int w = 0;
        int h = 0;
        if (!read_ppm_file(files_[index_], w, h, &out.pixels))
            throw std::runtime_error("failed to read P6 PPM frame: " + files_[index_].string());
        ++index_;
        out.frame_id = static_cast<int>(index_);
        out.width = w;
        out.height = h;
        out.channels = 3;
        return true;
    }

} // namespace SushiTrack::Inference
