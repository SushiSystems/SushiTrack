/**************************************************************************/
/* sushiai_runtime_handle.hpp                                             */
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
 * @file sushiai_runtime_handle.hpp
 * @brief Declares SushiAIRuntimeHandle, verifying ABI version and owning one sushiai_runtime_t.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiAI/c_api/vision_c.h>

namespace SushiTrack::Inference
{
    /** @brief RAII wrapper owning one process-shared SushiAI runtime handle. */
    class SushiAIRuntimeHandle final
    {
        public:
            /**
             * @brief Verifies sushiai_abi_version() and creates a SushiAI runtime for @p device.
             * @throws std::runtime_error On ABI mismatch or runtime creation failure.
             */
            explicit SushiAIRuntimeHandle(sushiai_device_kind_t device = SUSHIAI_DEVICE_AUTO);

            /** @brief Deleted: runtime handles are not copied. */
            SushiAIRuntimeHandle(const SushiAIRuntimeHandle&) = delete;

            /** @brief Deleted: runtime handles are not copied. */
            SushiAIRuntimeHandle& operator=(const SushiAIRuntimeHandle&) = delete;

            /** @brief Destroys the owned SushiAI runtime handle. */
            ~SushiAIRuntimeHandle();

            /** @brief Returns the underlying opaque C runtime handle. */
            [[nodiscard]] sushiai_runtime_t handle() const noexcept { return runtime_; }

        private:
            sushiai_runtime_t runtime_ = nullptr; /**< Owned C runtime handle. */
    };

} // namespace SushiTrack::Inference
