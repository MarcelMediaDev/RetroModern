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

} // namespace rm
