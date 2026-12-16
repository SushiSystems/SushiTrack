/**************************************************************************/
/* image_sequence_source.cpp                                              */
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
 * @file image_sequence_source.cpp
 * @brief Implements ImageSequenceSource.
 * @author Mustafa Garip
 */

#include <opencv/image_sequence_source.hpp>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>

#include <opencv2/imgcodecs.hpp>

namespace SushiTrack::Inference
{
    namespace
    {
        /** @brief Returns a lowercase copy of @p text. */
        std::string lower_copy(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        /** @brief Trims leading and trailing ASCII whitespace. */
        std::string trim(const std::string& text)
        {
            const std::size_t first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos)
                return {};
            const std::size_t last = text.find_last_not_of(" \t\r\n");
            return text.substr(first, last - first + 1);
        }

        /** @brief Natural alphanumeric comparator so `2.jpg` sorts before `10.jpg`. */
        bool natural_less(const std::string& a, const std::string& b)
        {
            std::size_t ia = 0;
            std::size_t ib = 0;
            while (ia < a.size() && ib < b.size())
            {
                if (std::isdigit(static_cast<unsigned char>(a[ia])) &&
                    std::isdigit(static_cast<unsigned char>(b[ib])))
                {
                    std::size_t ea = ia;
                    std::size_t eb = ib;
                    while (ea < a.size() && std::isdigit(static_cast<unsigned char>(a[ea])))
                        ++ea;
                    while (eb < b.size() && std::isdigit(static_cast<unsigned char>(b[eb])))
                        ++eb;
                    const unsigned long long va = std::stoull(a.substr(ia, ea - ia));
                    const unsigned long long vb = std::stoull(b.substr(ib, eb - ib));
                    if (va != vb)
                        return va < vb;
                    ia = ea;
                    ib = eb;
                }
                else
                {
                    if (a[ia] != b[ib])
                        return a[ia] < b[ib];
                    ++ia;
                    ++ib;
                }
            }
            return a.size() < b.size();
        }

        /** @brief Reports whether @p ext is a supported image file suffix. */
        bool is_image_ext(const std::string& ext)
        {
            const std::string e = lower_copy(ext);
            return e == ".jpg" || e == ".jpeg" || e == ".png" || e == ".bmp";
        }
    } // namespace

    ImageSequenceSource::ImageSequenceSource(const std::filesystem::path& folder)
    {
        std::filesystem::path image_dir = folder;
        std::string expected_ext;

        const std::filesystem::path seqinfo = folder / "seqinfo.ini";
        if (std::filesystem::is_regular_file(seqinfo))
        {
            std::ifstream in(seqinfo);
            std::string line;
            while (std::getline(in, line))
            {
                const std::size_t eq = line.find('=');
                if (eq == std::string::npos)
                    continue;
                const std::string key = trim(line.substr(0, eq));
                const std::string val = trim(line.substr(eq + 1));
                if (key == "imDir" && !val.empty())
                    image_dir = folder / val;
                else if (key == "imExt" && !val.empty())
                    expected_ext = lower_copy(val);
                else if (key == "frameRate" && !val.empty())
                {
                    try
                    {
                        const int parsed = std::stoi(val);
                        if (parsed > 0)
                            fps_ = parsed;
                    }
                    catch (...)
                    {
                    }
                }
            }
        }
        else if (std::filesystem::is_directory(folder / "img1"))
        {
            image_dir = folder / "img1";
        }

        if (!std::filesystem::is_directory(image_dir))
            throw std::runtime_error("image sequence directory not found: " + image_dir.string());

        for (const auto& entry : std::filesystem::directory_iterator(image_dir))
        {
            if (!entry.is_regular_file())
                continue;
            const std::string ext = lower_copy(entry.path().extension().string());
            if (!expected_ext.empty() ? (ext == expected_ext) : is_image_ext(ext))
                files_.push_back(entry.path());
        }

        if (files_.empty())
            throw std::runtime_error("no image frames found in: " + image_dir.string());

        std::sort(files_.begin(), files_.end(),
                  [](const std::filesystem::path& a, const std::filesystem::path& b)
                  {
                      return natural_less(a.filename().string(), b.filename().string());
                  });

        const cv::Mat probe = cv::imread(files_.front().string(), cv::IMREAD_COLOR);
        if (probe.empty())
            throw std::runtime_error("cannot decode first frame: " + files_.front().string());
        width_ = probe.cols;
        height_ = probe.rows;
    }

    bool ImageSequenceSource::next(Frame& out)
    {
        if (index_ >= files_.size())
            return false;

        const cv::Mat m = cv::imread(files_[index_].string(), cv::IMREAD_COLOR);
        if (m.empty())
            throw std::runtime_error("cannot decode image frame: " + files_[index_].string());

        ++index_;
        out.frame_id = static_cast<int>(index_);
        out.width = m.cols;
        out.height = m.rows;
        out.channels = m.channels();
        out.format = PixelFormat::Bgr8;
        const std::size_t row_bytes =
            static_cast<std::size_t>(m.cols) * static_cast<std::size_t>(m.channels());
        out.row_stride_bytes = row_bytes;
        out.pixels.resize(static_cast<std::size_t>(m.rows) * row_bytes);

        if (m.isContinuous())
        {
            std::memcpy(out.pixels.data(), m.data, out.pixels.size());
        }
        else
        {
            for (int y = 0; y < m.rows; ++y)
                std::memcpy(out.pixels.data() + static_cast<std::size_t>(y) * row_bytes, m.ptr(y),
                            row_bytes);
        }
        return true;
    }

} // namespace SushiTrack::Inference
