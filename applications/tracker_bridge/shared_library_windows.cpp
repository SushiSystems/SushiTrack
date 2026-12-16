/**************************************************************************/
/* shared_library_windows.cpp                                             */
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
 * @file shared_library_windows.cpp
 * @brief Windows LoadLibrary/GetProcAddress implementation of SharedLibrary.
 * @author Mustafa Garip
 */

#include <shared_library.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdexcept>
#include <string>
#include <utility>

namespace TrackerBridge
{
    namespace
    {
        /** @brief Formats the calling thread's last Win32 error code. */
        std::string last_win32_error()
        {
            const DWORD code = GetLastError();
            if (code == 0)
                return "no OS error";
            char* buffer = nullptr;
            const DWORD len = FormatMessageA(
                FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                    FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                reinterpret_cast<LPSTR>(&buffer), 0, nullptr);
            std::string message =
                (len > 0 && buffer != nullptr) ? std::string(buffer, len) : ("error " + std::to_string(code));
            if (buffer != nullptr)
                LocalFree(buffer);
            while (!message.empty() && (message.back() == '\r' || message.back() == '\n'))
                message.pop_back();
            return message;
        }
    } // namespace

    SharedLibrary::SharedLibrary(const std::filesystem::path& path) : path_(path)
    {
        HMODULE module = LoadLibraryW(path_.c_str());
        if (module == nullptr)
        {
            throw std::runtime_error("cannot load plugin library '" + path_.string() + "': " +
                                     last_win32_error());
        }
        handle_ = static_cast<void*>(module);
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
            FreeLibrary(static_cast<HMODULE>(handle_));
            handle_ = nullptr;
        }
    }

    void* SharedLibrary::symbol(const std::string& symbol_name) const
    {
        if (handle_ == nullptr)
            throw std::runtime_error("plugin library '" + path_.string() + "' is not loaded");
        FARPROC proc = GetProcAddress(static_cast<HMODULE>(handle_), symbol_name.c_str());
        if (proc == nullptr)
        {
            throw std::runtime_error("symbol '" + symbol_name + "' not found in '" +
                                     path_.string() + "': " + last_win32_error());
        }
        return reinterpret_cast<void*>(proc);
    }

} // namespace TrackerBridge
