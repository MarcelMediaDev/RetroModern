// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/MaterialAssets.h
//  Description: Creating .rmmat user material files in the project: empty ones and ones made from an image.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Serialization/MaterialSerializer.h"

#include <filesystem>
#include <string>
#include <string_view>

namespace rm::editor
{

// Where the editor writes new materials.
inline constexpr std::string_view kMaterialFolder = "Assets/Materials";

// Writes a new material file named after `name` into the project's material folder (a number is added when the name
// is taken). Returns its path relative to the project root, with '/' separators.
[[nodiscard]] Result<std::string> createMaterialFile(const std::filesystem::path& projectRoot, std::string_view name,
                                                     const MaterialFile& material);

// The material file that shows the image asset `texture` at `texturePath` (relative to the project root): an existing
// one that does nothing else, otherwise a new one named after the image. Returns its project-relative path.
[[nodiscard]] Result<std::string> materialFileForTexture(const std::filesystem::path& projectRoot, const Guid& texture,
                                                         std::string_view texturePath);

} // namespace rm::editor