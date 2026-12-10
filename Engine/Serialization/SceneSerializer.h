// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/SceneSerializer.h
//  Description: Saving and loading scenes as versioned rm.scene JSON, driven by the component metadata.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

class ComponentRegistry;
class Scene;

inline constexpr std::string_view kSceneFormat = "rm.scene";
// Increment when the shape or meaning of scene files changes, and add a migration from the previous version.
// Version 2 added folders.
inline constexpr uint32_t kSceneFormatVersion = 2;

// The scene as rm.scene JSON text: the environment and every object in hierarchy order, with its registered
// components (serialized properties only) and any unknown components it was loaded with. The same scene always gives
// the same text.
[[nodiscard]] std::string serializeScene(const Scene& scene, const ComponentRegistry& registry);

// Replaces the contents of `scene` with the scene in `text`, upgrading older format versions. Unknown components are
// kept for saving and unknown fields are ignored, each with a warning. On any error (malformed JSON, another format,
// a newer version, invalid values, duplicate or unknown GUIDs) returns an error naming `sourceName` and the JSON
// location, and leaves `scene` unchanged.
[[nodiscard]] Result<void> deserializeScene(std::string_view text, std::string_view sourceName,
                                            const ComponentRegistry& registry, Scene& scene);

// serializeScene() written atomically to `path` (parent folders are created).
[[nodiscard]] Result<void> saveScene(const std::filesystem::path& path, const Scene& scene,
                                     const ComponentRegistry& registry);

// deserializeScene() of the file at `path`.
[[nodiscard]] Result<void> loadScene(const std::filesystem::path& path, const ComponentRegistry& registry,
                                     Scene& scene);

} // namespace rm
