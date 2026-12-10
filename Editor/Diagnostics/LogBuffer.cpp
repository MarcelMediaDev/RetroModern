// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Diagnostics/LogBuffer.cpp
//  Description: Implementation of the console's log buffer.
// =====================================================================================================================

#include "Editor/Diagnostics/LogBuffer.h"

#include <chrono>
#include <ctime>
#include <format>

namespace rm::editor
{

namespace
{

std::string localTime()
{
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
    if (localtime_s(&local, &now) != 0)
    {
        return "--:--:--";
    }
    return std::format("{:02}:{:02}:{:02}", local.tm_hour, local.tm_min, local.tm_sec);
}

} // namespace

LogBuffer::LogBuffer()
    : m_sink(Log::addSink([this](const LogMessage& message) { add(message); }))
{
}

LogBuffer::~LogBuffer()
{
    Log::removeSink(m_sink);
}

bool LogBuffer::copyIfChanged(std::vector<LogEntry>& entries, uint64_t& version) const
{
    const std::scoped_lock lock(m_mutex);
    if (version == m_version)
    {
        return false;
    }
    entries.assign(m_entries.begin(), m_entries.end());
    version = m_version;
    return true;
}

void LogBuffer::clear()
{
    const std::scoped_lock lock(m_mutex);
    m_entries.clear();
    ++m_version;
}

void LogBuffer::add(const LogMessage& message)
{
    const std::scoped_lock lock(m_mutex);
    ++m_version;
    if (!m_entries.empty())
    {
        LogEntry& last = m_entries.back();
        if (last.level == message.level && last.category == message.category && last.text == message.text)
        {
            ++last.count;
            return;
        }
    }
    m_entries.push_back(LogEntry{.level = message.level,
                                 .category = std::string(message.category),
                                 .text = std::string(message.text),
                                 .time = localTime()});
    if (m_entries.size() > kCapacity)
    {
        m_entries.pop_front();
    }
}

} // namespace rm::editor
