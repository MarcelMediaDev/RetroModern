// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/JsonDocument.h
//  Description: Private to Engine/Serialization: the { "format", "version", "data" } document header shared by every
//               file format, with version checks and migrations. Include only from Engine/Serialization/*.cpp.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace rm::detail
{

using Json = nlohmann::ordered_json;

// Upgrades a document's "data" by one version. Never change a migration once it has been released; add a new one and
// a fixture file for it instead.
using Migration = void (*)(Json& data);

struct FileFormat
{
    std::string_view name;
    uint32_t version;
    // migrations[n] upgrades version n + 1 to version n + 2.
    std::span<const Migration> migrations;
};

// The document as text: the header with `format` and `version`, then `data`, indented by 2, ending in a newline.
[[nodiscard]] std::string documentToText(const FileFormat& format, Json data);

// Parses `text`, checks its header against `expected` and migrates its "data" to the current version. Errors are
// ParseError (Unsupported for newer versions) with the message "<sourceName>: <JSON pointer>: <problem>".
[[nodiscard]] Result<Json> parseDocument(std::string_view text, std::string_view sourceName,
                                         const FileFormat& expected);

} // namespace rm::detail
