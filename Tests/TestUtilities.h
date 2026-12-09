// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/TestUtilities.h
//  Description: Shared test helpers: a temporary directory that is deleted after the test, and a log capture that
//               records messages while silencing console output.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Log.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace rm::test
{

class TemporaryDirectory
{
public:
    TemporaryDirectory()
        : m_path(std::filesystem::temp_directory_path() / ("RetroModernTest-" + Guid::generate().toString()))
    {
        std::filesystem::create_directories(m_path);
    }

    ~TemporaryDirectory()
    {
        std::error_code error;
        std::filesystem::remove_all(m_path, error);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return m_path; }

private:
    std::filesystem::path m_path;
};

struct CapturedMessage
{
    LogLevel level;
    std::string category;
    std::string text;
};

class LogCapture
{
public:
    LogCapture()
        : m_previousLevel(Log::minLevel())
    {
        Log::setConsoleOutputEnabled(false);
        m_sink = Log::addSink(
            [this](const LogMessage& message)
            { messages.push_back({message.level, std::string(message.category), std::string(message.text)}); });
    }

    ~LogCapture()
    {
        Log::removeSink(m_sink);
        Log::setMinLevel(m_previousLevel);
        Log::setConsoleOutputEnabled(true);
    }

    LogCapture(const LogCapture&) = delete;
    LogCapture& operator=(const LogCapture&) = delete;

    [[nodiscard]] std::size_t countAtLeast(LogLevel level) const
    {
        return static_cast<std::size_t>(std::ranges::count_if(messages, [level](const CapturedMessage& message)
                                                              { return message.level >= level; }));
    }

    std::vector<CapturedMessage> messages;

private:
    LogSinkId m_sink = 0;
    LogLevel m_previousLevel;
};

} // namespace rm::test
