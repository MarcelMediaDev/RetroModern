// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/TerrainSerializer.h
//  Description: Reading and writing terrains as versioned rm.terrain JSON.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Geometry/Heightfield.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kTerrainFormat = "rm.terrain";
// Increment when the shape or meaning of .rmterrain files changes, and add a migration from the previous version.
inline constexpr uint32_t kTerrainFormatVersion = 1;
inline constexpr std::string_view kTerrainExtension = ".rmterrain";

// The terrain as rm.terrain JSON text: its size and spacing, then the heights (float32) and the layer of every cell as
// little-endian binary arrays stored as base64 strings. The same terrain gives the same text.
[[nodiscard]] std::string serializeTerrain(const geometry::Heightfield& field);

// Reads rm.terrain JSON text and checks it with geometry::validateHeightfield. Fails with ParseError
// ("<sourceName>: <JSON pointer>: <problem>") for damaged or invalid content, or Unsupported for a newer engine's file.
[[nodiscard]] Result<geometry::Heightfield> deserializeTerrain(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveTerrain(const std::filesystem::path& path, const geometry::Heightfield& field);
[[nodiscard]] Result<geometry::Heightfield> loadTerrain(const std::filesystem::path& path);

} // namespace rm