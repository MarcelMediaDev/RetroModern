// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ObjImporter.h
//  Description: Imports Wavefront OBJ models with their MTL materials and diffuse textures (tinyobjloader).
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// One object per OBJ object or group (with a child per material when it uses several); faces are triangulated.
// Files without normals get flat normals. Setting "scale" (default 1) multiplies every position, for files made in
// other units (0.01 for centimetres).
class ObjImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "obj";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Model; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override;
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm
