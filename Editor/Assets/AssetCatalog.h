// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Assets/AssetCatalog.h
//  Description: What the Asset Browser and the inspector's resource pickers list: the meshes, materials and textures
//               that can be chosen with readable names, and the folders of a project's assets.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{
class AssetDatabase;
class ResourceRegistry;
struct AssetRecord;
} // namespace rm

namespace rm::editor
{

enum class ResourceKind : uint8_t
{
    Mesh,
    Material,
    Texture,
    Sound,
    Font,
};

struct ResourceChoice
{
    Guid id;
    std::string name;
};

// Drag and drop payload types; each payload is one Guid. Models are dragged by their asset GUID.
inline constexpr const char* kModelPayload = "RM_MODEL";
[[nodiscard]] const char* payloadType(ResourceKind kind);

// The registered resources of `kind` that can be chosen: the built-in ones first, then those imported from the
// project's assets ("crate.png", or "box.obj: Lid" for a part of a model), sorted by name.
[[nodiscard]] std::vector<ResourceChoice> resourceChoices(ResourceKind kind, const AssetDatabase& assets,
                                                          const ResourceRegistry& resources);

// The registered resources of `kind` that one asset produced, named as in resourceChoices(), in key order.
[[nodiscard]] std::vector<ResourceChoice> assetParts(const AssetRecord& asset, ResourceKind kind,
                                                     const ResourceRegistry& resources);

// The name of `id` among `choices`, "None" for the nil GUID, or a name made from the GUID when it is not listed
// ("Missing ..." when nothing of that kind is registered under it).
[[nodiscard]] std::string resourceName(const Guid& id, ResourceKind kind, const std::vector<ResourceChoice>& choices,
                                       const ResourceRegistry& resources);

// The folder part of a project-relative asset path ("Assets/Models" for "Assets/Models/box.obj") and the file name.
[[nodiscard]] std::string_view assetFolder(std::string_view path);
[[nodiscard]] std::string_view assetFileName(std::string_view path);

// Every folder that holds assets, with the folders above them, sorted ("Assets", "Assets/Models", ...).
[[nodiscard]] std::vector<std::string> assetFolders(const AssetDatabase& assets);

} // namespace rm::editor
