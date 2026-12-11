// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Assets/AssetCatalog.cpp
//  Description: Implementation of the resource choices and asset folders.
// =====================================================================================================================

#include "Editor/Assets/AssetCatalog.h"

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Assets/StarterMaterials.h"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <utility>

namespace rm::editor
{

namespace
{

struct BuiltinChoice
{
    ResourceKind kind;
    Guid id;
    std::string_view name;
};

constexpr std::array kBuiltins{
    BuiltinChoice{ResourceKind::Mesh, builtin::kCubeMesh, "Cube (built-in)"},
    BuiltinChoice{ResourceKind::Mesh, builtin::kSphereMesh, "Sphere (built-in)"},
    BuiltinChoice{ResourceKind::Mesh, builtin::kCylinderMesh, "Cylinder (built-in)"},
    BuiltinChoice{ResourceKind::Mesh, builtin::kPlaneMesh, "Plane (built-in)"},
    BuiltinChoice{ResourceKind::Material, builtin::kDefaultMaterial, "Default (built-in)"},
};

bool isRegistered(const Guid& id, ResourceKind kind, const ResourceRegistry& resources)
{
    switch (kind)
    {
    case ResourceKind::Mesh:
        return resources.findMesh(id).isValid();
    case ResourceKind::Material:
        return resources.findMaterial(id).isValid();
    case ResourceKind::Texture:
        return resources.findTexture(id).isValid();
    case ResourceKind::Sound:
        return resources.findSound(id) != nullptr;
    case ResourceKind::Font:
        return resources.findFont(id) != nullptr;
    }
    return false;
}

std::string_view keyPrefix(ResourceKind kind)
{
    switch (kind)
    {
    case ResourceKind::Mesh:
        return "mesh";
    case ResourceKind::Material:
        return "material";
    case ResourceKind::Texture:
        return "texture";
    case ResourceKind::Sound:
        return "sound";
    case ResourceKind::Font:
        return "font";
    }
    return "";
}

// "Lid" for "mesh/Lid", "shape #2" for "mesh#2".
std::string partName(std::string_view key, std::string_view prefix)
{
    const std::string_view rest = key.substr(prefix.size());
    if (rest.starts_with('/'))
    {
        return std::string(rest.substr(1));
    }
    return std::format("{} {}", prefix == "mesh" ? "shape" : prefix, rest);
}

} // namespace

const char* payloadType(ResourceKind kind)
{
    switch (kind)
    {
    case ResourceKind::Mesh:
        return "RM_MESH";
    case ResourceKind::Material:
        return "RM_MATERIAL";
    case ResourceKind::Texture:
        return "RM_TEXTURE";
    case ResourceKind::Sound:
        return "RM_SOUND";
    case ResourceKind::Font:
        return "RM_FONT";
    }
    return "RM_UNKNOWN";
}

std::vector<ResourceChoice> resourceChoices(ResourceKind kind, const AssetDatabase& assets,
                                            const ResourceRegistry& resources)
{
    std::vector<ResourceChoice> choices;
    for (const BuiltinChoice& builtin : kBuiltins)
    {
        if (builtin.kind == kind && isRegistered(builtin.id, kind, resources))
        {
            choices.push_back(ResourceChoice{builtin.id, std::string(builtin.name)});
        }
    }
    if (kind == ResourceKind::Material)
    {
        for (const StarterMaterial& starter : starterMaterials())
        {
            if (isRegistered(starter.id, kind, resources))
            {
                choices.push_back(ResourceChoice{starter.id, std::string(starter.name) + " (built-in)"});
            }
        }
    }
    const std::size_t builtinCount = choices.size();
    for (const AssetRecord& asset : assets.assets())
    {
        std::ranges::move(assetParts(asset, kind, resources), std::back_inserter(choices));
    }
    std::ranges::sort(choices.begin() + static_cast<std::ptrdiff_t>(builtinCount), choices.end(), {},
                      &ResourceChoice::name);
    return choices;
}

std::vector<ResourceChoice> assetParts(const AssetRecord& asset, ResourceKind kind, const ResourceRegistry& resources)
{
    std::vector<ResourceChoice> parts;
    const std::string_view file = assetFileName(asset.path);
    if (isRegistered(asset.id, kind, resources))
    {
        parts.push_back(ResourceChoice{asset.id, std::string(file)});
    }
    const std::string_view prefix = keyPrefix(kind);
    for (const auto& [key, id] : asset.meta.subAssets)
    {
        if (key.starts_with(prefix) && key.size() > prefix.size() &&
            (key[prefix.size()] == '/' || key[prefix.size()] == '#') && isRegistered(id, kind, resources))
        {
            parts.push_back(ResourceChoice{id, std::format("{}: {}", file, partName(key, prefix))});
        }
    }
    return parts;
}

std::string resourceName(const Guid& id, ResourceKind kind, const std::vector<ResourceChoice>& choices,
                         const ResourceRegistry& resources)
{
    if (!id.isValid())
    {
        return "None";
    }
    if (const auto found = std::ranges::find(choices, id, &ResourceChoice::id); found != choices.end())
    {
        return found->name;
    }
    const std::string shortId = id.toString().substr(0, 8);
    return isRegistered(id, kind, resources) ? std::format("Unlisted ({})", shortId)
                                             : std::format("Missing ({})", shortId);
}

std::string_view assetFolder(std::string_view path)
{
    const std::size_t slash = path.rfind('/');
    return slash == std::string_view::npos ? std::string_view() : path.substr(0, slash);
}

std::string_view assetFileName(std::string_view path)
{
    const std::size_t slash = path.rfind('/');
    return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

std::vector<std::string> assetFolders(const AssetDatabase& assets)
{
    std::vector<std::string> folders;
    for (const AssetRecord& asset : assets.assets())
    {
        for (std::string_view folder = assetFolder(asset.path); !folder.empty(); folder = assetFolder(folder))
        {
            if (!std::ranges::contains(folders, folder))
            {
                folders.emplace_back(folder);
            }
        }
    }
    std::ranges::sort(folders);
    return folders;
}

} // namespace rm::editor
