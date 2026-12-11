// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/GeometryImporter.h
//  Description: Importer for .rmgeo files, the editable meshes written by the editor.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Reads and checks the mesh. It is not uploaded: the geometry system builds renderer meshes from the geometry library,
// which the editor fills from the asset database (AssetDatabase::findGeometry).
class GeometryImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "geometry";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Geometry; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm
