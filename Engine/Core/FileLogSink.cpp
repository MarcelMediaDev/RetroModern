// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FileLogSink.cpp
//  Description: Implementation of the file log sink.
// =====================================================================================================================

#include "Engine/Core/FileLogSink.h"

#include <chrono>
#include <format>
#include <system_error>
#include <utility>

namespace rm
{

Result<std::unique_ptr<FileLogSink>> FileLogSink::open(const std::filesystem::path& path)
{
    std::error_code error;
    if (path.has_parent_path())
    {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
        {
            return makeError(ErrorCode::IoError, "Could not create log directory {}: {}", path.parent_path().string(),
                             error.message());
        }
    }

    std::ofstream stream(path, std::ios::out | std::ios::trunc);
    if (!stream)
    {
        return makeError(ErrorCode::IoError, "Could not open log file {}", path.string());
    }
    return std::make_unique<FileLogSink>(PrivateTag{}, path, std::move(stream));
}

FileLogSink::FileLogSink(PrivateTag, std::filesystem::path path, std::ofstream stream)
    : m_path(std::move(path))
    , m_stream(std::move(stream))
{
    m_sinkId = Log::addSink([this](const LogMessage& message) { write(message); });
}

FileLogSink::~FileLogSink()
{
    Log::removeSink(m_sinkId);
}

void FileLogSink::write(const LogMessage& message)
{
    const auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    m_stream << std::format("[{:%Y-%m-%d %H:%M:%S}] [{}] [{}] {}\n", now, toString(message.level), message.category,
                            message.text);
    // Flushed per message so the log survives a crash.
    m_stream.flush();
}

} // namespace rm
