// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FileLogSink.h
//  Description: Writes every log message to a text file for the lifetime of the object. The file is replaced each
//               time it is opened, so it always holds the most recent session.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Log.h"
#include "Engine/Core/Result.h"

#include <filesystem>
#include <fstream>
#include <memory>

namespace rm
{

class FileLogSink
{
    struct PrivateTag
    {
    };

public:
    // Creates the parent directory if needed and starts receiving log messages.
    [[nodiscard]] static Result<std::unique_ptr<FileLogSink>> open(const std::filesystem::path& path);

    FileLogSink(PrivateTag, std::filesystem::path path, std::ofstream stream);
    ~FileLogSink();

    FileLogSink(const FileLogSink&) = delete;
    FileLogSink& operator=(const FileLogSink&) = delete;
    FileLogSink(FileLogSink&&) = delete;
    FileLogSink& operator=(FileLogSink&&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return m_path; }

private:
    void write(const LogMessage& message);

    std::filesystem::path m_path;
    std::ofstream m_stream;
    LogSinkId m_sinkId = 0;
};

} // namespace rm
