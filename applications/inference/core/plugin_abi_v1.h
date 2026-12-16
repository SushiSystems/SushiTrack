/**************************************************************************/
/* plugin_abi_v1.h                                                        */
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
 * @file plugin_abi_v1.h
 * @brief Declares the dynamic C plugin ABIs for external detectors and ReID feature extractors.
 * @author Mustafa Garip
 */

#ifndef SUSHITRACK_INFERENCE_PLUGIN_ABI_V1_H
#define SUSHITRACK_INFERENCE_PLUGIN_ABI_V1_H

#include <stddef.h>
#include <stdint.h>

#include <tracker_bridge.h>

/** @brief ABI version expected from detector and ReID plugin descriptor tables. */
#define SUSHITRACK_INFER_PLUGIN_ABI_V1 1u

/** @brief Exported symbol name for a detector plugin shared library. */
#define SUSHITRACK_DETECTOR_PLUGIN_SYMBOL "sushitrack_detector_plugin_v1"

/** @brief Exported symbol name for a ReID feature extractor plugin shared library. */
#define SUSHITRACK_REID_PLUGIN_SYMBOL "sushitrack_reid_plugin_v1"

#ifdef __cplusplus
extern "C"
{
#endif

    /** @brief C frame view passed across detector and ReID plugin boundaries. */
    typedef struct
    {
        const uint8_t* data;     /**< Pointer to row 0, byte 0. */
        int32_t width;           /**< Width in pixels. */
        int32_t height;          /**< Height in pixels. */
        int32_t channels;        /**< Channels per pixel. */
        size_t row_stride_bytes; /**< Bytes between row starts; 0 means packed. */
        int32_t pixel_format;    /**< 0 = RGB8, 1 = BGR8. */
    } sushitrack_plugin_frame_t;

    /** @brief Function table exported by a dynamic detector plugin. */
    typedef struct
    {
        uint32_t abi_version; /**< Must equal SUSHITRACK_INFER_PLUGIN_ABI_V1. */
        const char* (*name)(void);
        void* (*create)(const char* config_json);
        int (*detect)(void* handle, const sushitrack_plugin_frame_t* frame, CDetection* out_dets,
                      size_t max_dets, size_t* out_count);
        void (*destroy)(void* handle);
        const char* (*last_error)(void);
    } sushitrack_detector_plugin_v1_t;

    /** @brief Function table exported by a dynamic ReID feature extractor plugin. */
    typedef struct
    {
        uint32_t abi_version; /**< Must equal SUSHITRACK_INFER_PLUGIN_ABI_V1. */
        const char* (*name)(void);
        void* (*create)(const char* config_json);
        int (*extract)(void* handle, const sushitrack_plugin_frame_t* frame,
                       const CDetection* dets, size_t det_count, float* out_feats,
                       size_t max_floats, size_t* out_dim);
        void (*destroy)(void* handle);
        const char* (*last_error)(void);
    } sushitrack_reid_plugin_v1_t;

    /** @brief Factory entry point for SUSHITRACK_DETECTOR_PLUGIN_SYMBOL. */
    typedef const sushitrack_detector_plugin_v1_t* (*sushitrack_detector_plugin_fn)(void);

    /** @brief Factory entry point for SUSHITRACK_REID_PLUGIN_SYMBOL. */
    typedef const sushitrack_reid_plugin_v1_t* (*sushitrack_reid_plugin_fn)(void);

#ifdef __cplusplus
}
#endif

#endif /* SUSHITRACK_INFERENCE_PLUGIN_ABI_V1_H */
