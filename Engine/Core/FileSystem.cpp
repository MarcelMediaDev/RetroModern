// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FileSystem.cpp
//  Description: Implementation of the file helpers.
// =====================================================================================================================

#include "Engine/Core/FileSystem.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace rm
{

Result<std::string> readTextFile(const std::filesystem::path& path)
{
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error))
    {
        return makeError(ErrorCode::NotFound, "File not found: {}", path.string());
    }

    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        return makeError(ErrorCode::IoError, "Could not open file: {}", path.string());
    }

    std::string text{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    if (stream.bad())
    {
        return makeError(ErrorCode::IoError, "Failed while reading file: {}", path.string());
    }
    return text;
}

Result<void> writeTextFileAtomically(const std::filesystem::path& path, std::string_view text)
{
    std::error_code error;
    if (path.has_parent_path())
    {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
        {
            return makeError(ErrorCode::IoError, "Could not create the folder {}: {}", path.parent_path().string(),
                             error.message());
        }
    }

    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream)
        {
            return makeError(ErrorCode::IoError, "Could not create file: {}", temporary.string());
        }
        stream.write(text.data(), static_cast<std::streamsize>(text.size()));
        stream.flush();
        if (!stream)
        {
            stream.close();
            std::filesystem::remove(temporary, error);
            return makeError(ErrorCode::IoError, "Failed while writing file: {}", temporary.string());
        }
    }

    std::filesystem::rename(temporary, path, error);
    if (error)
    {
        const std::string reason = error.message();
        std::filesystem::remove(temporary, error);
        return makeError(ErrorCode::IoError, "Could not replace {}: {}", path.string(), reason);
    }
    return {};
}

std::string pathToUtf8(const std::filesystem::path& path)
{
    const std::u8string text = path.u8string();
    return {text.begin(), text.end()};
}

std::filesystem::path pathFromUtf8(std::string_view text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

} // namespace rm
