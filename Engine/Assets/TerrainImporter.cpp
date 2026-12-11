// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/TerrainImporter.cpp
//  Description: Implementation of the terrain importer.
// =====================================================================================================================
#include "Engine/Assets/TerrainImporter.h"

#include "Engine/Serialization/TerrainSerializer.h"

#include <array>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 1> kExtensions{".rmterrain"};

} // namespace

std::span<const std::string_view> TerrainImporter::extensions() const
{
    return kExtensions;
}

Result<ImportedAsset> TerrainImporter::import(const std::filesystem::path& source, const AssetMeta& /*meta*/) const
{
    Result<geometry::Heightfield> field = loadTerrain(source);
    if (!field)
    {
        return std::unexpected(field.error());
    }
    ImportedAsset asset;
    asset.terrain = std::move(*field);
    return asset;
}

} // namespace rm