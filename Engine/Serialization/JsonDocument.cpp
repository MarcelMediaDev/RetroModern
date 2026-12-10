// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/JsonDocument.cpp
//  Description: Implementation of the shared document header handling.
// =====================================================================================================================

#include "Engine/Serialization/JsonDocument.h"

namespace rm::detail
{

std::string documentToText(const FileFormat& format, Json data)
{
    Json document = Json::object();
    document["format"] = std::string(format.name);
    document["version"] = format.version;
    document["data"] = std::move(data);
    return document.dump(2) + "\n";
}

Result<Json> parseDocument(std::string_view text, std::string_view sourceName, const FileFormat& expected)
{
    Json document;
    try
    {
        document = Json::parse(text);
    }
    catch (const Json::parse_error& error)
    {
        return makeError(ErrorCode::ParseError, "{}: invalid JSON at byte {}: {}", sourceName, error.byte,
                         error.what());
    }
    if (!document.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /: must be an object", sourceName);
    }
    const auto format = document.find("format");
    if (format == document.end() || !format->is_string() || format->get<std::string>() != expected.name)
    {
        return makeError(ErrorCode::ParseError, "{}: /format: must be \"{}\"", sourceName, expected.name);
    }
    const auto version = document.find("version");
    if (version == document.end() || !version->is_number_unsigned() || version->get<uint64_t>() < 1)
    {
        return makeError(ErrorCode::ParseError, "{}: /version: must be a whole number of at least 1", sourceName);
    }
    const uint64_t fileVersion = version->get<uint64_t>();
    if (fileVersion > expected.version)
    {
        return makeError(ErrorCode::Unsupported,
                         "{}: /version: the file is version {}, but this engine reads up to version {}", sourceName,
                         fileVersion, expected.version);
    }
    if (!document.contains("data"))
    {
        return makeError(ErrorCode::ParseError, "{}: /data: is missing", sourceName);
    }
    for (uint64_t from = fileVersion; from < expected.version; ++from)
    {
        expected.migrations[from - 1](document["data"]);
    }
    return document;
}

} // namespace rm::detail
