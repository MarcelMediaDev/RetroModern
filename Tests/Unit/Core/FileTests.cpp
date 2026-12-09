// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Core/FileTests.cpp
//  Description: Unit tests for readTextFile and FileLogSink.
// =====================================================================================================================

#include "Engine/Core/FileLogSink.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <fstream>

TEST_CASE("readTextFile returns the file contents", "[core][filesystem]")
{
    const rm::test::TemporaryDirectory directory;
    const auto path = directory.path() / "hello.txt";
    std::ofstream(path, std::ios::binary) << "line one\nline two\n";

    const rm::Result<std::string> text = rm::readTextFile(path);
    REQUIRE(text.has_value());
    CHECK(*text == "line one\nline two\n");
}

TEST_CASE("readTextFile reports a missing file as NotFound", "[core][filesystem]")
{
    const rm::test::TemporaryDirectory directory;
    const rm::Result<std::string> text = rm::readTextFile(directory.path() / "missing.txt");
    REQUIRE_FALSE(text.has_value());
    CHECK(text.error().code == rm::ErrorCode::NotFound);
}

TEST_CASE("FileLogSink writes messages to the file and stops when destroyed", "[core][log]")
{
    const rm::test::TemporaryDirectory directory;
    const auto path = directory.path() / "Logs" / "Test.log";
    {
        const rm::test::LogCapture silenceConsole;
        auto sink = rm::FileLogSink::open(path);
        REQUIRE(sink.has_value());
        RM_LOG_WARN("FileTest", "written {}", 1);
    }
    RM_LOG_WARN("FileTest", "not written");

    const rm::Result<std::string> contents = rm::readTextFile(path);
    REQUIRE(contents.has_value());
    CHECK(contents->find("[Warn] [FileTest] written 1") != std::string::npos);
    CHECK(contents->find("not written") == std::string::npos);
}
