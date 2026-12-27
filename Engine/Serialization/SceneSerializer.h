// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/SceneSerializer.h
//  Description: Saving and loading scenes and prefabs as versioned rm.scene and rm.prefab JSON, driven by the
//               component metadata.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{

class ComponentRegistry;
class PrefabLibrary;
class Scene;

inline constexpr std::string_view kSceneFormat = "rm.scene";
// Increment when the shape or meaning of scene files changes, and add a migration from the previous version.
// Version 2 added folders, version 3 prefab instances, version 4 curved ramps that fill their size box.
// Version 5 adds an optional named render preset to the environment.
inline constexpr uint32_t kSceneFormatVersion = 5;

inline constexpr std::string_view kPrefabFormat = "rm.prefab";
// Version 2 made curved ramps fill their size box.
inline constexpr uint32_t kPrefabFormatVersion = 2;

// The scene as rm.scene JSON text: the environment and every object in hierarchy order, with its registered
// components (serialized properties only) and any unknown components it was loaded with. Objects of prefab instances
// store only the properties that differ from their prefab, which is looked up in `prefabs`; when the prefab is not
// there, all properties are written and a warning is logged. The same scene always gives the same text.
[[nodiscard]] std::string serializeScene(const Scene& scene, const ComponentRegistry& registry,
                                         const PrefabLibrary* prefabs = nullptr);

// Replaces the contents of `scene` with the scene in `text`, upgrading older format versions. Prefab instances are
// rebuilt from `prefabs` and their stored differences applied again. Unknown components are kept for saving and
// unknown fields are ignored, each with a warning. On any error (malformed JSON, another format, a newer version,
// invalid values, duplicate or unknown GUIDs, prefabs or prefab objects that are not loaded) returns an error naming
// `sourceName` and the JSON location, and leaves `scene` unchanged.
[[nodiscard]] Result<void> deserializeScene(std::string_view text, std::string_view sourceName,
                                            const ComponentRegistry& registry, Scene& scene,
                                            const PrefabLibrary* prefabs = nullptr);

// serializeScene() written atomically to `path` (parent folders are created).
[[nodiscard]] Result<void> saveScene(const std::filesystem::path& path, const Scene& scene,
                                     const ComponentRegistry& registry, const PrefabLibrary* prefabs = nullptr);

// deserializeScene() of the file at `path`.
[[nodiscard]] Result<void> loadScene(const std::filesystem::path& path, const ComponentRegistry& registry, Scene& scene,
                                     const PrefabLibrary* prefabs = nullptr);

// Some objects with all their descendants as rm.scene JSON text without an environment, for copying objects within
// or between scenes (undo, clipboard). `roots` are GUIDs of objects of `scene`, none inside another; each keeps its
// parent's GUID, so deserializeObjects() puts it back under the same parent.
[[nodiscard]] std::string serializeObjects(const Scene& scene, std::span<const Guid> roots,
                                           const ComponentRegistry& registry, const PrefabLibrary* prefabs = nullptr);

// Adds the objects in `text` (serializeObjects()) to `scene` with their GUIDs and returns the GUIDs of the roots in
// order; each root is appended to its parent's children (or the root objects). Fails like deserializeScene(), and
// also when a root's parent is not in `scene` or an object's GUID is already used there, leaving `scene` unchanged.
[[nodiscard]] Result<std::vector<Guid>> deserializeObjects(std::string_view text, std::string_view sourceName,
                                                           const ComponentRegistry& registry, Scene& scene,
                                                           const PrefabLibrary* prefabs = nullptr);

// A prefab's content (a scene with one root object and no prefab instances, see PrefabLibrary) as rm.prefab JSON
// text: the objects as in a scene file, without an environment.
[[nodiscard]] std::string serializePrefab(const Scene& content, const ComponentRegistry& registry);

// Replaces `content` with the prefab in `text`. Fails like deserializeScene(), and also when the prefab does not have
// exactly one root object or contains prefab instances.
[[nodiscard]] Result<void> deserializePrefab(std::string_view text, std::string_view sourceName,
                                             const ComponentRegistry& registry, Scene& content);

[[nodiscard]] Result<void> savePrefab(const std::filesystem::path& path, const Scene& content,
                                      const ComponentRegistry& registry);
[[nodiscard]] Result<void> loadPrefab(const std::filesystem::path& path, const ComponentRegistry& registry,
                                      Scene& content);

} // namespace rm
