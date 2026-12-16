/**************************************************************************/
/* tracker_plugin_v1.h                                                    */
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
 * @file tracker_plugin_v1.h
 * @brief Declares the dynamic C plugin ABI for external trackers.
 * @author Mustafa Garip
 */

#ifndef SUSHITRACK_TRACKER_PLUGIN_V1_H
#define SUSHITRACK_TRACKER_PLUGIN_V1_H

#include <stddef.h>
#include <stdint.h>

#include <tracker_bridge.h>

/** @brief ABI version expected from sushitrack_tracker_plugin_v1(). */
#define SUSHITRACK_TRACKER_PLUGIN_ABI_V1 1u

/** @brief Exported factory symbol name looked up in tracker plugin shared libraries. */
#define SUSHITRACK_TRACKER_PLUGIN_SYMBOL "sushitrack_tracker_plugin_v1"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @brief Function table exported by a dynamic tracker plugin. */
    typedef struct
    {
        uint32_t abi_version; /**< Must equal SUSHITRACK_TRACKER_PLUGIN_ABI_V1. */
        const char* (*name)(void);
        void* (*create)(const char* config_json);
        void (*set_frame_rate)(void* handle, int fps);
        int (*update)(void* handle, const CDetection* dets, size_t det_count, float dt,
                      CTrackResult* out_tracks, size_t max_tracks, size_t* out_count);
        void (*destroy)(void* handle);
        const char* (*last_error)(void);
    } sushitrack_tracker_plugin_v1_t;

    /** @brief Entry point signature exported as SUSHITRACK_TRACKER_PLUGIN_SYMBOL. */
    typedef const sushitrack_tracker_plugin_v1_t* (*sushitrack_tracker_plugin_fn)(void);

#ifdef __cplusplus
}
#endif

#endif /* SUSHITRACK_TRACKER_PLUGIN_V1_H */
