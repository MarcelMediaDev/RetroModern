// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/GeometryImporter.cpp
//  Description: GeometryImporter implementation.
// =====================================================================================================================

#include "Engine/Assets/GeometryImporter.h"

#include "Engine/Serialization/GeometrySerializer.h"

#include <array>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 1> kExtensions{".rmgeo"};

} // namespace

std::span<const std::string_view> GeometryImporter::extensions() const
{
    return kExtensions;
}

Result<ImportedAsset> GeometryImporter::import(const std::filesystem::path& source, const AssetMeta& /*meta*/) const
{
    Result<geometry::PolyMesh> mesh = loadGeometry(source);
    if (!mesh)
    {
        return std::unexpected(mesh.error());
    }
    ImportedAsset asset;
    asset.geometry = std::move(*mesh);
    return asset;
}

} // namespace rm
