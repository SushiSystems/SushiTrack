/**************************************************************************/
/* shared_library.hpp                                                     */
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
 * @file shared_library.hpp
 * @brief Declares RAII shared-library loading for dynamic plugin ABIs.
 * @author Mustafa Garip
 */

#pragma once

#include <filesystem>
#include <string>

namespace TrackerBridge
{
    /** @brief Owns one dynamically loaded shared library handle (LoadLibrary / dlopen). */
    class SharedLibrary final
    {
        public:
            /** @brief Loads @p path; throws std::runtime_error with OS diagnostic on failure. */
            explicit SharedLibrary(const std::filesystem::path& path);

            /** @brief Deleted: shared library handles are moved, not copied. */
            SharedLibrary(const SharedLibrary&) = delete;

            /** @brief Deleted: shared library handles are moved, not copied. */
            SharedLibrary& operator=(const SharedLibrary&) = delete;

            /** @brief Transfers ownership of the native library handle. */
            SharedLibrary(SharedLibrary&& other) noexcept;

            /** @brief Transfers ownership of the native library handle. */
            SharedLibrary& operator=(SharedLibrary&& other) noexcept;

            /** @brief Unloads the library when open. */
            ~SharedLibrary();

            /** @brief Resolves @p symbol_name; throws std::runtime_error when absent. */
            [[nodiscard]] void* symbol(const std::string& symbol_name) const;

            /** @brief Returns the loaded library path. */
            [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

        private:
            /** @brief Closes handle_ when non-null. */
            void close() noexcept;

            std::filesystem::path path_; /**< Loaded library path for diagnostics. */
            void* handle_ = nullptr;     /**< Platform native module handle. */
    };

} // namespace TrackerBridge
