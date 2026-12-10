// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/AssetMetaSerializer.h
//  Description: Saving and loading asset sidecar files (<source file>.meta, for example crate.png.meta) as versioned
//               rm.meta JSON.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetMeta.h"
#include "Engine/Core/Result.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kAssetMetaFormat = "rm.meta";
// Increment when the shape or meaning of .meta files changes, and add a migration from the previous version.
inline constexpr uint32_t kAssetMetaFormatVersion = 1;
inline constexpr std::string_view kAssetMetaExtension = ".meta";

// The sidecar file of `source`: the same path with ".meta" appended.
[[nodiscard]] std::filesystem::path metaPathFor(const std::filesystem::path& source);

// The meta as rm.meta JSON text. The same meta always gives the same text.
[[nodiscard]] std::string serializeAssetMeta(const AssetMeta& meta);

// Reads rm.meta JSON text. Fails with ParseError ("<sourceName>: <JSON pointer>: <problem>") when the text is not a
// valid meta (including a nil or malformed GUID or an empty importer), or Unsupported when it is from a newer engine.
// Unknown fields are ignored with a warning.
[[nodiscard]] Result<AssetMeta> deserializeAssetMeta(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveAssetMeta(const std::filesystem::path& path, const AssetMeta& meta);
[[nodiscard]] Result<AssetMeta> loadAssetMeta(const std::filesystem::path& path);

} // namespace rm
