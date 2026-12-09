// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Log.cpp
//  Description: Thread-safe logger implementation: level filtering, timestamped console output and dispatch to
//               registered sinks.
// =====================================================================================================================

#include "Engine/Core/Log.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <vector>

namespace rm
{

namespace
{

struct SinkEntry
{
    LogSinkId id = 0;
    LogSink sink;
};

struct LogState
{
    std::mutex mutex;
    std::vector<SinkEntry> sinks;
    LogSinkId nextId = 1;
    bool consoleOutput = true;
    std::atomic<LogLevel> minLevel = LogLevel::Info;
};

LogState& state()
{
    static LogState instance;
    return instance;
}

void writeToConsole(const LogMessage& message)
{
    const auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const std::string line =
        std::format("[{:%H:%M:%S}] [{}] [{}] {}\n", now, toString(message.level), message.category, message.text);
    std::FILE* stream = message.level >= LogLevel::Warn ? stderr : stdout;
    std::fputs(line.c_str(), stream);
}

} // namespace

std::string_view toString(LogLevel level)
{
    switch (level)
    {
    case LogLevel::Trace:
        return "Trace";
    case LogLevel::Debug:
        return "Debug";
    case LogLevel::Info:
        return "Info";
    case LogLevel::Warn:
        return "Warn";
    case LogLevel::Error:
        return "Error";
    case LogLevel::Fatal:
        return "Fatal";
    }
    return "Unknown";
}

void Log::write(LogLevel level, std::string_view category, std::string_view text)
{
    if (!isEnabled(level))
    {
        return;
    }

    const LogMessage message{level, category, text};
    LogState& s = state();
    const std::scoped_lock lock(s.mutex);
    if (s.consoleOutput)
    {
        writeToConsole(message);
    }
    for (const SinkEntry& entry : s.sinks)
    {
        entry.sink(message);
    }
}

LogSinkId Log::addSink(LogSink sink)
{
    LogState& s = state();
    const std::scoped_lock lock(s.mutex);
    const LogSinkId id = s.nextId++;
    s.sinks.push_back(SinkEntry{id, std::move(sink)});
    return id;
}

void Log::removeSink(LogSinkId id)
{
    LogState& s = state();
    const std::scoped_lock lock(s.mutex);
    std::erase_if(s.sinks, [id](const SinkEntry& entry) { return entry.id == id; });
}

void Log::setConsoleOutputEnabled(bool enabled)
{
    LogState& s = state();
    const std::scoped_lock lock(s.mutex);
    s.consoleOutput = enabled;
}

void Log::setMinLevel(LogLevel level)
{
    state().minLevel.store(level, std::memory_order_relaxed);
}

LogLevel Log::minLevel()
{
    return state().minLevel.load(std::memory_order_relaxed);
}

} // namespace rm
