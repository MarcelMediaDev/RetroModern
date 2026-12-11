// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/MaterialSerializer.h
//  Description: Reading and writing rm.material (.rmmat) files: a user material's colour, texture and sidedness.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kMaterialFormat = "rm.material";
// Increment when the shape or meaning of .rmmat files changes, and add a migration from the previous version.
// v2 (2026-12-11): the texture is a GUID instead of a path.
inline constexpr uint32_t kMaterialFormatVersion = 2;
inline constexpr std::string_view kMaterialExtension = ".rmmat";

// A user material: a Lit/Standard material with a colour, a texture and a side setting.
struct MaterialFile
{
    glm::vec3 baseColor{1.0f}; // as shown by a colour picker (sRGB), 0 to 1; multiplied with the texture
    // The registered texture resource drawn on the surface: an image asset or a part of a model; nil for none.
    Guid texture;
    bool doubleSided = false; // draw both sides of every face (leaves, paper)

    bool operator==(const MaterialFile&) const = default;
};

// The GUID of the image a version 1 file names by its path (relative to the file's folder, '/' separators); nil
// when it is unknown.
using LegacyTextureResolver = std::function<Guid(std::string_view path)>;

[[nodiscard]] std::string serializeMaterial(const MaterialFile& material);

// Fails with ParseError ("<sourceName>: <JSON pointer>: <problem>") for damaged or invalid content, or Unsupported for
// a newer engine's file. A version 1 file's image path is turned into a GUID by `resolveLegacy`; without one, or when
// it does not know the path, the material has no texture and a warning is logged.
[[nodiscard]] Result<MaterialFile> deserializeMaterial(std::string_view text, std::string_view sourceName,
                                                       const LegacyTextureResolver& resolveLegacy = {});

[[nodiscard]] Result<void> saveMaterial(const std::filesystem::path& path, const MaterialFile& material);
// Version 1 image paths are resolved through the image's .meta file.
[[nodiscard]] Result<MaterialFile> loadMaterial(const std::filesystem::path& path);

} // namespace rm