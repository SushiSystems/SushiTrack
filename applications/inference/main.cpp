/**************************************************************************/
/* main.cpp                                                               */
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
 * @file main.cpp
 * @brief Composition root of `sushitrack_infer`: parses flags and runs TrackingPipeline.
 * @author Mustafa Garip
 */

#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <default_trackers.hpp>
#include <plugin_tracker_adapter.hpp>
#include <tracker_registry.hpp>
#include <core/feature_extractor.hpp>
#include <core/frame_sink.hpp>
#include <core/mot_file_detector.hpp>
#include <core/mot_writers.hpp>
#include <core/plugin_detector.hpp>
#include <core/plugin_extractor.hpp>
#include <core/ppm_sequence_source.hpp>
#include <core/profile_sink.hpp>
#include <core/tracking_pipeline.hpp>
#ifdef SUSHITRACK_HAS_OPENCV
#include <opencv/image_sequence_source.hpp>
#include <opencv/opencv_display_sink.hpp>
#include <opencv/opencv_video_source.hpp>
#include <opencv/opencv_video_writer_sink.hpp>
#endif
#include <sushiai/sushiai_detector.hpp>
#include <sushiai/sushiai_runtime_handle.hpp>

namespace
{
    using namespace SushiTrack::Inference;

    /** @brief Parsed command-line options of `sushitrack_infer`. */
    struct Arguments
    {
        std::string source;
        std::string detector = "sushiai";
        std::filesystem::path model;
        std::filesystem::path weights;
        std::filesystem::path detector_plugin;
        std::filesystem::path detector_config;
        std::filesystem::path detections_file;
        std::string device = "auto";
        std::string precision = "fp32";
        float conf = -1.0f;
        float nms = -1.0f;
        int class_agnostic_nms = -1;
        std::vector<int> classes;
        std::filesystem::path reid_plugin;
        std::filesystem::path reid_config;
        std::string tracker = "sushitrack";
        std::filesystem::path tracker_plugin;
        std::filesystem::path tracker_config;
        std::filesystem::path emit_det;
        std::filesystem::path emit_pred;
        std::filesystem::path save_video;
        std::filesystem::path profile_dir;
        bool headless = false;
        bool stress = false;
    };

    /** @brief Prints CLI usage to stderr. */
    void print_usage()
    {
        std::cerr
            << "usage: sushitrack_infer --source <video|index|dir> [--detector sushiai|mot-file|plugin]\n"
            << "                        [--model <model.json> --weights <model.sushi>]\n"
            << "                        [--detector-plugin <path>] [--detector-config <path>]\n"
            << "                        [--detections <det.txt>] [--device auto|gpu|cpu]\n"
            << "                        [--precision fp32|fp16]\n"
            << "                        [--conf <f>] [--nms <f>] [--class-agnostic-nms]\n"
            << "                        [--classes <id,...>] [--reid-plugin <path>]\n"
            << "                        [--tracker <name>] [--tracker-plugin <path>]\n"
            << "                        [--tracker-config <path>] [--emit-det <path>]\n"
            << "                        [--emit-pred <path>] [--save <video.mp4>]\n"
            << "                        [--headless] [--stress] [--profile <dir>]\n";
    }

    /** @brief Reads an entire UTF-8 file into a string when @p path is non-empty. */
    std::string read_text_file(const std::filesystem::path& path)
    {
        if (path.empty())
            return {};
        std::ifstream in(path);
        if (!in.is_open())
            throw std::runtime_error("cannot read config file: " + path.string());
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    /** @brief Parses a comma-separated list of integer class IDs. */
    std::vector<int> parse_classes(const std::string& text)
    {
        std::vector<int> out;
        std::stringstream ss(text);
        std::string item;
        while (std::getline(ss, item, ','))
        {
            if (!item.empty())
                out.push_back(std::stoi(item));
        }
        return out;
    }

    /** @brief Converts `--device` text into sushiai_device_kind_t. */
    sushiai_device_kind_t parse_device(const std::string& text)
    {
        if (text == "auto")
            return SUSHIAI_DEVICE_AUTO;
        if (text == "gpu")
            return SUSHIAI_DEVICE_GPU;
        if (text == "cpu")
            return SUSHIAI_DEVICE_CPU;
        throw std::runtime_error("unknown --device '" + text + "' (use auto, gpu or cpu)");
    }

    /** @brief Converts `--precision` text into sushiai_precision_t. */
    sushiai_precision_t parse_precision(const std::string& text)
    {
        if (text == "fp32")
            return SUSHIAI_PRECISION_FP32;
        if (text == "fp16")
            return SUSHIAI_PRECISION_FP16;
        throw std::runtime_error("unknown --precision '" + text + "' (use fp32 or fp16)");
    }

    /** @brief Parses argv into Arguments; returns false on usage/flag error. */
    bool parse_args(int argc, char** argv, Arguments& args)
    {
        for (int i = 1; i < argc; ++i)
        {
            const std::string flag = argv[i];
            if (flag == "--help" || flag == "-h")
                return false;
            if (flag == "--headless")
            {
                args.headless = true;
                continue;
            }
            if (flag == "--stress")
            {
                args.stress = true;
                args.headless = true;
                continue;
            }
            if (flag == "--class-agnostic-nms")
            {
                args.class_agnostic_nms = 1;
                continue;
            }
            if (i + 1 >= argc)
            {
                std::cerr << "sushitrack_infer: " << flag << " requires a value\n";
                return false;
            }
            const std::string val = argv[++i];
            if (flag == "--source")
                args.source = val;
            else if (flag == "--detector")
                args.detector = val;
            else if (flag == "--model")
                args.model = val;
            else if (flag == "--weights")
                args.weights = val;
            else if (flag == "--detector-plugin")
                args.detector_plugin = val;
            else if (flag == "--detector-config")
                args.detector_config = val;
            else if (flag == "--detections")
                args.detections_file = val;
            else if (flag == "--device")
                args.device = val;
            else if (flag == "--precision")
                args.precision = val;
            else if (flag == "--conf")
                args.conf = std::stof(val);
            else if (flag == "--nms")
                args.nms = std::stof(val);
            else if (flag == "--classes")
                args.classes = parse_classes(val);
            else if (flag == "--reid-plugin")
                args.reid_plugin = val;
            else if (flag == "--reid-config")
                args.reid_config = val;
            else if (flag == "--tracker")
                args.tracker = val;
            else if (flag == "--tracker-plugin")
                args.tracker_plugin = val;
            else if (flag == "--tracker-config")
                args.tracker_config = val;
            else if (flag == "--emit-det")
                args.emit_det = val;
            else if (flag == "--emit-pred")
                args.emit_pred = val;
            else if (flag == "--save")
                args.save_video = val;
            else if (flag == "--profile")
                args.profile_dir = val;
            else
            {
                std::cerr << "sushitrack_infer: unknown flag " << flag << "\n";
                return false;
            }
        }
        if (args.source.empty())
        {
            std::cerr << "sushitrack_infer: --source is required\n";
            return false;
        }
        return true;
    }
} // namespace

/** @brief Entry point of `sushitrack_infer`. */
int main(int argc, char** argv)
{
    Arguments args;
    try
    {
        if (!parse_args(argc, argv, args))
        {
            print_usage();
            return 2;
        }

        std::unique_ptr<FrameSource> source;
        bool wall_clock_dt = false;
        if (std::filesystem::is_directory(args.source))
        {
#ifdef SUSHITRACK_HAS_OPENCV
            source = std::make_unique<ImageSequenceSource>(args.source);
#else
            source = std::make_unique<PpmSequenceSource>(args.source);
#endif
        }
        else
        {
#ifdef SUSHITRACK_HAS_OPENCV
            auto video = std::make_unique<OpenCvVideoSource>(args.source);
            wall_clock_dt = video->is_live_camera();
            source = std::move(video);
#else
            throw std::runtime_error(
                "video/camera input requires OpenCV (install opencv4 via `st setup` and rebuild, "
                "or pass a folder of P6 .ppm frames)");
#endif
        }

        DetectionFilter filter{args.classes};
        std::unique_ptr<SushiAIRuntimeHandle> runtime;
        std::unique_ptr<Detector> detector;

        if (args.detector == "sushiai")
        {
            if (args.model.empty() || args.weights.empty())
            {
                throw std::runtime_error(
                    "--detector sushiai requires --model <model.json> and --weights <model.sushi>");
            }
            runtime = std::make_unique<SushiAIRuntimeHandle>(parse_device(args.device));
            sushiai_detector_options_t options = sushiai_detector_options_default();
            if (args.conf >= 0.0f)
                options.score_threshold = args.conf;
            if (args.nms >= 0.0f)
                options.suppression_threshold = args.nms;
            options.class_agnostic_nms = args.class_agnostic_nms;
            options.precision = parse_precision(args.precision);
            detector = std::make_unique<SushiAIDetector>(*runtime, args.model, args.weights,
                                                         options, filter);
        }
        else if (args.detector == "mot-file")
        {
            if (args.detections_file.empty())
                throw std::runtime_error("--detector mot-file requires --detections <det.txt>");
            detector = std::make_unique<MotFileDetector>(args.detections_file, filter);
        }
        else if (args.detector == "plugin")
        {
            if (args.detector_plugin.empty())
                throw std::runtime_error("--detector plugin requires --detector-plugin <path>");
            detector = std::make_unique<PluginDetector>(
                args.detector_plugin, read_text_file(args.detector_config), filter);
        }
        else
        {
            throw std::runtime_error("unknown --detector '" + args.detector +
                                     "' (use sushiai, mot-file or plugin)");
        }

        std::unique_ptr<FeatureExtractor> extractor;
        if (!args.reid_plugin.empty())
        {
            extractor = std::make_unique<PluginFeatureExtractor>(
                args.reid_plugin, read_text_file(args.reid_config));
        }
        else
        {
            extractor = std::make_unique<NullFeatureExtractor>();
        }

        TrackerBridge::TrackerRegistry tracker_registry;
        TrackerBridge::register_default_trackers(tracker_registry);
        if (!args.tracker_plugin.empty())
        {
            const std::string plugin_name = TrackerBridge::register_tracker_plugin(
                tracker_registry, args.tracker_plugin, read_text_file(args.tracker_config));
            if (args.tracker == "sushitrack")
                args.tracker = plugin_name;
        }

        std::unique_ptr<TrackerBridge::TrackerAdapter> tracker =
            tracker_registry.create(args.tracker);
        if (!tracker)
            throw std::runtime_error("unknown tracker '" + args.tracker + "'");

        std::vector<std::unique_ptr<FrameSink>> sinks;
        if (!args.profile_dir.empty())
        {
            const std::string stream_name =
                std::filesystem::path(args.source).stem().string().empty()
                    ? "stream"
                    : std::filesystem::path(args.source).stem().string();
            const std::size_t expected =
                source->total_frames() > 0 ? static_cast<std::size_t>(source->total_frames()) : 0U;
            sinks.push_back(std::make_unique<ProfileFrameSink>(args.profile_dir, tracker->name(),
                                                               stream_name, expected));
        }
        if (!args.emit_det.empty())
            sinks.push_back(std::make_unique<MotDetectionWriterSink>(args.emit_det));
        if (!args.emit_pred.empty())
            sinks.push_back(std::make_unique<MotPredictionWriterSink>(args.emit_pred));
        if (!args.headless && !args.save_video.empty())
        {
#ifdef SUSHITRACK_HAS_OPENCV
            sinks.push_back(std::make_unique<OpenCvVideoWriterSink>(
                args.save_video, source->fps(), source->width(), source->height()));
#else
            throw std::runtime_error(
                "--save requires OpenCV (install opencv4 via `st setup` and rebuild)");
#endif
        }
        if (!args.headless)
        {
#ifdef SUSHITRACK_HAS_OPENCV
            sinks.push_back(std::make_unique<OpenCvDisplaySink>("SushiTrack - " + tracker->name()));
#endif
        }

        TrackingPipeline pipeline(*source, *detector, *extractor, *tracker, std::move(sinks),
                                  wall_clock_dt);
        const PipelineStats stats = pipeline.run();

        std::cout << "Processed " << stats.frames_processed << " frames (" << stats.total_detections
                  << " detections, " << stats.total_tracks << " tracks) in " << std::fixed
                  << std::setprecision(2) << stats.total_seconds << "s (" << stats.average_fps()
                  << " FPS)\n";
        return 0;
    }
    catch (const std::exception& exc)
    {
        std::cerr << "sushitrack_infer: " << exc.what() << "\n";
        return 1;
    }
}
