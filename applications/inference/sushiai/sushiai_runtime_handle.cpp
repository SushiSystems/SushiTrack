/**************************************************************************/
/* sushiai_runtime_handle.cpp                                             */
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
 * @file sushiai_runtime_handle.cpp
 * @brief Implements SushiAIRuntimeHandle.
 * @author Mustafa Garip
 */

#include <sushiai/sushiai_runtime_handle.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>

namespace SushiTrack::Inference
{
    SushiAIRuntimeHandle::SushiAIRuntimeHandle(sushiai_device_kind_t device)
    {
        const std::uint32_t loaded = sushiai_abi_version();
        if (loaded != SUSHIAI_VISION_ABI_VERSION)
        {
            throw std::runtime_error(
                "sushitrack_infer: SushiAI::vision_c ABI mismatch: expected version " +
                std::to_string(SUSHIAI_VISION_ABI_VERSION) + ", loaded version " +
                std::to_string(loaded) + " from sushiai_vision_c shared library");
        }

        const sushiai_vision_status_t status = sushiai_runtime_create(device, &runtime_);
        if (status != SUSHIAI_VISION_OK || runtime_ == nullptr)
        {
            const char* detail = sushiai_vision_last_error();
            throw std::runtime_error(
                "sushitrack_infer: failed to initialise SushiAI runtime: " +
                std::string(detail != nullptr && detail[0] != '\0' ? detail : "unknown error"));
        }
    }

    SushiAIRuntimeHandle::~SushiAIRuntimeHandle()
    {
        if (runtime_ != nullptr)
            sushiai_runtime_destroy(runtime_);
    }

} // namespace SushiTrack::Inference
