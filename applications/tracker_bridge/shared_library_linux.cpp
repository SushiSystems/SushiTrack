/**************************************************************************/
/* shared_library_linux.cpp                                               */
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
 * @file shared_library_linux.cpp
 * @brief POSIX dlopen/dlsym implementation of SharedLibrary.
 * @author Mustafa Garip
 */

#include <shared_library.hpp>

#include <dlfcn.h>

#include <stdexcept>
#include <string>
#include <utility>

namespace TrackerBridge
{
    SharedLibrary::SharedLibrary(const std::filesystem::path& path) : path_(path)
    {
        handle_ = dlopen(path_.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (handle_ == nullptr)
        {
            const char* err = dlerror();
            throw std::runtime_error("cannot load plugin library '" + path_.string() + "': " +
                                     (err != nullptr ? err : "unknown dlopen error"));
        }
    }

    SharedLibrary::SharedLibrary(SharedLibrary&& other) noexcept
        : path_(std::move(other.path_)), handle_(other.handle_)
    {
        other.handle_ = nullptr;
    }

    SharedLibrary& SharedLibrary::operator=(SharedLibrary&& other) noexcept
    {
        if (this != &other)
        {
            close();
            path_ = std::move(other.path_);
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    SharedLibrary::~SharedLibrary()
    {
        close();
    }

    void SharedLibrary::close() noexcept
    {
        if (handle_ != nullptr)
        {
            dlclose(handle_);
            handle_ = nullptr;
        }
    }

    void* SharedLibrary::symbol(const std::string& symbol_name) const
    {
        if (handle_ == nullptr)
            throw std::runtime_error("plugin library '" + path_.string() + "' is not loaded");
        dlerror();
        void* sym = dlsym(handle_, symbol_name.c_str());
        const char* err = dlerror();
        if (err != nullptr || sym == nullptr)
        {
            throw std::runtime_error("symbol '" + symbol_name + "' not found in '" +
                                     path_.string() + "': " + (err != nullptr ? err : "null symbol"));
        }
        return sym;
    }

} // namespace TrackerBridge
