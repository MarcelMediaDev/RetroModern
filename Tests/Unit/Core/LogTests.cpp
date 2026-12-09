// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Core/LogTests.cpp
//  Description: Unit tests for the logger: sink delivery, formatting, level filtering and sink removal.
// =====================================================================================================================

#include "Engine/Core/Log.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Log sinks receive formatted messages with level and category", "[core][log]")
{
    const rm::test::LogCapture capture;
    RM_LOG_WARN("Renderer", "Created {}x{} target", 320, 240);

    REQUIRE(capture.messages.size() == 1);
    CHECK(capture.messages[0].level == rm::LogLevel::Warn);
    CHECK(capture.messages[0].category == "Renderer");
    CHECK(capture.messages[0].text == "Created 320x240 target");
}

TEST_CASE("Messages below the minimum level are discarded", "[core][log]")
{
    const rm::test::LogCapture capture;
    rm::Log::setMinLevel(rm::LogLevel::Error);
    RM_LOG_INFO("Test", "dropped");
    RM_LOG_ERROR("Test", "kept");

    REQUIRE(capture.messages.size() == 1);
    CHECK(capture.messages[0].text == "kept");
}

TEST_CASE("Removed sinks no longer receive messages", "[core][log]")
{
    const rm::test::LogCapture silenceConsole;
    int calls = 0;
    const rm::LogSinkId id = rm::Log::addSink([&calls](const rm::LogMessage&) { ++calls; });
    RM_LOG_INFO("Test", "first");
    rm::Log::removeSink(id);
    RM_LOG_INFO("Test", "second");

    CHECK(calls == 1);
}
