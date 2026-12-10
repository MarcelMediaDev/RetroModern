// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/LogBufferTests.cpp
//  Description: Unit tests for the console's log buffer.
// =====================================================================================================================

#include "Editor/Diagnostics/LogBuffer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

using rm::editor::LogBuffer;
using rm::editor::LogEntry;

TEST_CASE("The log buffer keeps messages and folds repeats", "[editor][console]")
{
    const rm::test::LogCapture quiet;
    LogBuffer buffer;
    std::vector<LogEntry> entries;
    uint64_t version = 0;
    REQUIRE(buffer.copyIfChanged(entries, version));
    CHECK(entries.empty());
    CHECK_FALSE(buffer.copyIfChanged(entries, version));

    RM_LOG_WARN("Test", "first");
    RM_LOG_WARN("Test", "first");
    RM_LOG_ERROR("Test", "second");
    REQUIRE(buffer.copyIfChanged(entries, version));
    REQUIRE(entries.size() == 2);
    CHECK(entries[0].level == rm::LogLevel::Warn);
    CHECK(entries[0].category == "Test");
    CHECK(entries[0].text == "first");
    CHECK(entries[0].count == 2);
    CHECK(entries[0].time.size() == 8);
    CHECK(entries[1].count == 1);

    buffer.clear();
    REQUIRE(buffer.copyIfChanged(entries, version));
    CHECK(entries.empty());
}

TEST_CASE("The log buffer drops the oldest messages beyond its capacity", "[editor][console]")
{
    const rm::test::LogCapture quiet;
    LogBuffer buffer;
    for (std::size_t index = 0; index < LogBuffer::kCapacity + 10; ++index)
    {
        RM_LOG_WARN("Test", "message {}", index);
    }
    std::vector<LogEntry> entries;
    uint64_t version = 0;
    REQUIRE(buffer.copyIfChanged(entries, version));
    REQUIRE(entries.size() == LogBuffer::kCapacity);
    CHECK(entries.front().text == "message 10");
}
