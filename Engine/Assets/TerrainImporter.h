// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/TerrainImporter.h
//  Description: Imports .rmterrain files: the heights and surface layers of a terrain.
// =====================================================================================================================
#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Reads and checks the terrain. It is not uploaded: the geometry system builds renderer meshes from the terrain
// library, which the editor fills from the asset database (AssetDatabase::findTerrain).
class TerrainImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "terrain";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Terrain; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm