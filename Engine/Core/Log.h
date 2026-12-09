// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Log.h
//  Description: Engine logging API: log levels, messages, pluggable sinks and the RM_LOG_* macros that format
//               messages with std::format.
// =====================================================================================================================

#pragma once

#include <cstdint>
#include <format>
#include <functional>
#include <string_view>
#include <utility>

namespace rm
{

enum class LogLevel : uint8_t
{
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Fatal,
};

[[nodiscard]] std::string_view toString(LogLevel level);

struct LogMessage
{
    LogLevel level = LogLevel::Info;
    std::string_view category;
    std::string_view text;
};

using LogSink = std::function<void(const LogMessage&)>;
using LogSinkId = uint32_t;

// The logger is one of the few process-wide services: log macros must be usable from any module
// without passing a context. Sinks are invoked under a lock and must not log recursively.
class Log
{
public:
    static void write(LogLevel level, std::string_view category, std::string_view text);

    [[nodiscard]] static LogSinkId addSink(LogSink sink);
    static void removeSink(LogSinkId id);

    static void setConsoleOutputEnabled(bool enabled);

    static void setMinLevel(LogLevel level);
    [[nodiscard]] static LogLevel minLevel();
    [[nodiscard]] static bool isEnabled(LogLevel level) { return level >= minLevel(); }
};

template <typename... Args>
void logFormat(LogLevel level, std::string_view category, std::format_string<Args...> fmt, Args&&... args)
{
    if (!Log::isEnabled(level))
    {
        return;
    }
    Log::write(level, category, std::format(fmt, std::forward<Args>(args)...));
}

} // namespace rm

#define RM_LOG_TRACE(category, ...) ::rm::logFormat(::rm::LogLevel::Trace, category, __VA_ARGS__)
#define RM_LOG_DEBUG(category, ...) ::rm::logFormat(::rm::LogLevel::Debug, category, __VA_ARGS__)
#define RM_LOG_INFO(category, ...) ::rm::logFormat(::rm::LogLevel::Info, category, __VA_ARGS__)
#define RM_LOG_WARN(category, ...) ::rm::logFormat(::rm::LogLevel::Warn, category, __VA_ARGS__)
#define RM_LOG_ERROR(category, ...) ::rm::logFormat(::rm::LogLevel::Error, category, __VA_ARGS__)
#define RM_LOG_FATAL(category, ...) ::rm::logFormat(::rm::LogLevel::Fatal, category, __VA_ARGS__)
