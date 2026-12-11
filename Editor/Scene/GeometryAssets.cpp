// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/GeometryAssets.cpp
//  Description: Loading and saving of editable meshes.
// =====================================================================================================================

#include "Editor/Scene/GeometryAssets.h"

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/GeometryImporter.h"
#include "Engine/Assets/TerrainImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/GeometrySerializer.h"
#include "Engine/Serialization/TerrainSerializer.h"

#include <entt/entity/registry.hpp>

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace rm::editor
{

namespace
{

void loadOne(const AssetDatabase& assets, geometry::GeometryLibrary& library, const Guid& id, std::size_t& loaded)
{
    const geometry::PolyMesh* mesh = assets.findGeometry(id);
    if (mesh == nullptr || library.isChanged(id))
    {
        return;
    }
    if (const geometry::PolyMesh* current = library.find(id); current != nullptr && *current == *mesh)
    {
        return;
    }
    library.setLoaded(id, *mesh);
    ++loaded;
}

// The file of the asset `id`: the one the asset database knows, or a new Assets/World/<prefix>-<guid>.<extension> whose
// .meta file (written first, so the asset database never meets the file without the GUID the scene uses) holds `id`.
Result<std::filesystem::path> destinationFor(const std::filesystem::path& projectRoot, const AssetDatabase& assets,
                                             const Guid& id, std::string_view prefix, std::string_view extension,
                                             std::string_view importer, uint32_t importerVersion)
{
    if (const AssetRecord* record = assets.find(id); record != nullptr)
    {
        return projectRoot / pathFromUtf8(record->path);
    }
    const std::string text = id.toString();
    std::filesystem::path path =
        projectRoot / kGeometryFolder / pathFromUtf8(std::format("{}-{}{}", prefix, text.substr(0, 8), extension));
    if (std::filesystem::exists(path))
    {
        path = projectRoot / kGeometryFolder / pathFromUtf8(std::format("{}-{}{}", prefix, text, extension));
    }
    const AssetMeta meta{.id = id, .importer = std::string(importer), .importerVersion = importerVersion};
    if (const Result<void> written = saveAssetMeta(metaPathFor(path), meta); !written)
    {
        return std::unexpected(written.error());
    }
    return path;
}
} // namespace

std::size_t loadGeometryAssets(const AssetDatabase& assets, geometry::GeometryLibrary& library,
                               std::span<const Guid> assetIds)
{
    std::size_t loaded = 0;
    if (assetIds.empty())
    {
        for (const AssetRecord& asset : assets.assets())
        {
            if (asset.type == AssetType::Geometry)
            {
                loadOne(assets, library, asset.id, loaded);
            }
        }
        return loaded;
    }
    for (const Guid& id : assetIds)
    {
        loadOne(assets, library, id, loaded);
    }
    return loaded;
}

Result<std::size_t> saveChangedGeometry(const std::filesystem::path& projectRoot, const AssetDatabase& assets,
                                        geometry::GeometryLibrary& library, const Scene& scene)
{
    std::vector<Guid> used;
    for (const entt::entity entity : scene.registry().view<EditableMeshComponent>())
    {
        const Guid& id = scene.registry().get<EditableMeshComponent>(entity).geometry;
        if (library.isChanged(id) && !std::ranges::contains(used, id))
        {
            used.push_back(id);
        }
    }

    std::size_t saved = 0;
    for (const Guid& id : used)
    {
        const geometry::PolyMesh* mesh = library.find(id);
        if (mesh == nullptr)
        {
            continue;
        }
        const Result<std::filesystem::path> path = destinationFor(projectRoot, assets, id, "Shape", kGeometryExtension,
                                                                  GeometryImporter::kId, GeometryImporter{}.version());
        if (!path)
        {
            return std::unexpected(path.error());
        }
        if (const Result<void> written = saveGeometry(*path, *mesh); !written)
        {
            return std::unexpected(written.error());
        }
        library.markSaved(id);
        ++saved;
        RM_LOG_INFO("Editor", "Saved the editable shape {}", pathToUtf8(*path));
    }
    return saved;
}

std::size_t loadTerrainAssets(const AssetDatabase& assets, geometry::TerrainLibrary& library,
                              std::span<const Guid> assetIds)
{
    std::size_t loaded = 0;
    const auto loadOne = [&](const Guid& id)
    {
        const geometry::Heightfield* field = assets.findTerrain(id);
        if (field == nullptr || library.isChanged(id))
        {
            return;
        }
        if (const geometry::Heightfield* current = library.find(id); current != nullptr && *current == *field)
        {
            return;
        }
        library.setLoaded(id, *field);
        ++loaded;
    };
    if (assetIds.empty())
    {
        for (const AssetRecord& asset : assets.assets())
        {
            if (asset.type == AssetType::Terrain)
            {
                loadOne(asset.id);
            }
        }
        return loaded;
    }
    for (const Guid& id : assetIds)
    {
        loadOne(id);
    }
    return loaded;
}

Result<std::size_t> saveChangedTerrains(const std::filesystem::path& projectRoot, const AssetDatabase& assets,
                                        geometry::TerrainLibrary& library, const Scene& scene)
{
    std::vector<Guid> used;
    for (const entt::entity entity : scene.registry().view<TerrainComponent>())
    {
        const Guid& id = scene.registry().get<TerrainComponent>(entity).terrain;
        if (library.isChanged(id) && !std::ranges::contains(used, id))
        {
            used.push_back(id);
        }
    }

    std::size_t saved = 0;
    for (const Guid& id : used)
    {
        const geometry::Heightfield* field = library.find(id);
        if (field == nullptr)
        {
            continue;
        }
        const Result<std::filesystem::path> path = destinationFor(projectRoot, assets, id, "Terrain", kTerrainExtension,
                                                                  TerrainImporter::kId, TerrainImporter{}.version());
        if (!path)
        {
            return std::unexpected(path.error());
        }
        if (const Result<void> written = saveTerrain(*path, *field); !written)
        {
            return std::unexpected(written.error());
        }
        library.markSaved(id);
        ++saved;
        RM_LOG_INFO("Editor", "Saved the terrain {}", pathToUtf8(*path));
    }
    return saved;
}

} // namespace rm::editor