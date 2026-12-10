// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Diagnostics/LogBuffer.h
//  Description: Keeps the most recent log messages for the console panel, folding repeats of the same message.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Log.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace rm::editor
{

struct LogEntry
{
    LogLevel level = LogLevel::Info;
    std::string category;
    std::string text;
    std::string time;   // local time of the first occurrence, "HH:MM:SS"
    uint32_t count = 1; // how many times in a row it was logged
};

// Receives every log message while it exists. Messages may arrive from any thread.
class LogBuffer
{
public:
    // The oldest entries are dropped beyond this many.
    static constexpr std::size_t kCapacity = 5000;

    LogBuffer();
    ~LogBuffer();

    LogBuffer(const LogBuffer&) = delete;
    LogBuffer& operator=(const LogBuffer&) = delete;
    LogBuffer(LogBuffer&&) = delete;
    LogBuffer& operator=(LogBuffer&&) = delete;

    // Copies the entries into `entries` if they changed since `version` was last updated by this call; returns
    // whether they were copied. Start with version 0.
    bool copyIfChanged(std::vector<LogEntry>& entries, uint64_t& version) const;

    void clear();

private:
    void add(const LogMessage& message);

    mutable std::mutex m_mutex;
    std::deque<LogEntry> m_entries;
    uint64_t m_version = 1;
    LogSinkId m_sink = 0;
};

} // namespace rm::editor
