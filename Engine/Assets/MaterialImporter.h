// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/MaterialImporter.h
//  Description: The importer of user materials (.rmmat).
// =====================================================================================================================
#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Reads the material and its texture. The material is the asset itself (its GUID is the asset's), its texture a part
// of it. The file the texture comes from is a dependency, so the material is imported again when the image changes.
class MaterialImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "material";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Material; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm