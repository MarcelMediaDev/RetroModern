// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/MaterialSerializer.h
//  Description: Reading and writing rm.material (.rmmat) files: a user material's colour, texture and sidedness.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Result.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kMaterialFormat = "rm.material";
// Increment when the shape or meaning of .rmmat files changes, and add a migration from the previous version.
inline constexpr uint32_t kMaterialFormatVersion = 1;
inline constexpr std::string_view kMaterialExtension = ".rmmat";

// A user material: a Lit/Standard material with a colour, a texture and a side setting.
struct MaterialFile
{
    glm::vec3 baseColor{1.0f}; // as shown by a colour picker (sRGB), 0 to 1; multiplied with the texture
    // The texture image, as a path relative to the folder of the .rmmat file with '/' separators; empty for none.
    std::string texture;
    bool doubleSided = false; // draw both sides of every face (leaves, paper)

    bool operator==(const MaterialFile&) const = default;
};

[[nodiscard]] std::string serializeMaterial(const MaterialFile& material);

// Fails with ParseError ("<sourceName>: <JSON pointer>: <problem>") for damaged or invalid content, or Unsupported for
// a newer engine's file.
[[nodiscard]] Result<MaterialFile> deserializeMaterial(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveMaterial(const std::filesystem::path& path, const MaterialFile& material);
[[nodiscard]] Result<MaterialFile> loadMaterial(const std::filesystem::path& path);

} // namespace rm