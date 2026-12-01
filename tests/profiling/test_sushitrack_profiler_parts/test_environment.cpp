/**************************************************************************/
/* test_environment.cpp                                                   */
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
 * @file test_environment.cpp
 * @brief Tests the facts SushiTrack adds to a record and that two such records compare.
 * @author Mustafa Garip
 */

#include <SushiTrack/profiling/profiling.hpp>

#if SUSHITRACK_ENABLE_PROFILER

#include <regex>
#include <string>

#include <gtest/gtest.h>

#include <SushiProfiler/compare/compare_records.hpp>

#include <support/profile_session.hpp>

using namespace SushiTrack;

namespace
{
    /// @brief Returns the value of environment fact @p name of @p record, or `<absent>`.
    std::string fact(const SushiProfiler::RunRecord& record, const std::string& name)
    {
        for (const SushiProfiler::Fact& entry : record.environment)
        {
            if (entry.name == name)
                return entry.value;
        }
        return "<absent>";
    }

    /// @brief Runs five empty frames under a session and returns its record.
    SushiProfiler::RunRecord short_record()
    {
        ProfiledFrames session(5U);
        EXPECT_TRUE(session.ok()) << session.error();
        for (int frame = 0; frame < 5; ++frame)
        {
            session.frame(
                []
                {
                    SUSHITRACK_ZONE("parts_test", ProfilerKeys::K_GROUP_TRACK);
                });
        }
        return session.finish();
    }
} // namespace

/**
 * @brief A record made through the contributor holds the library fact, a version that reads as
 *        major.minor.patch, a commit that is a hexadecimal id or `unknown`, the profile level
 *        and a UTC date.
 */
TEST(Medium_SushiTrackProfilerPartsTest, RecordHoldsTheLibraryFacts)
{
    const SushiProfiler::RunRecord record = short_record();

    EXPECT_NE(fact(record, ProfilerKeys::K_FACT_LIBRARY), "<absent>");
    EXPECT_TRUE(std::regex_match(fact(record, ProfilerKeys::K_FACT_VERSION),
                                 std::regex(R"(\d+\.\d+\.\d+.*)")))
        << fact(record, ProfilerKeys::K_FACT_VERSION);
    EXPECT_TRUE(std::regex_match(fact(record, ProfilerKeys::K_FACT_COMMIT),
                                 std::regex(R"([0-9a-f]{7,40}|unknown)")))
        << fact(record, ProfilerKeys::K_FACT_COMMIT);
    EXPECT_EQ(fact(record, ProfilerKeys::K_FACT_PROFILE_LEVEL),
              std::to_string(SUSHITRACK_PROFILE_LEVEL));
    EXPECT_TRUE(std::regex_match(fact(record, ProfilerKeys::K_FACT_DATE),
                                 std::regex(R"(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z)")))
        << fact(record, ProfilerKeys::K_FACT_DATE);
}

/**
 * @brief Two records made one after the other in one process compare without a refusal, which
 *        also needs a second session to start after the first stopped.
 */
TEST(Medium_SushiTrackProfilerPartsTest, TwoRecordsFromOneProcessCompare)
{
    const SushiProfiler::RunRecord baseline = short_record();
    const SushiProfiler::RunRecord candidate = short_record();

    const SushiProfiler::Comparison comparison =
        SushiProfiler::compare_records(baseline, candidate);

    EXPECT_TRUE(comparison.ok()) << comparison.error;
}

#endif
