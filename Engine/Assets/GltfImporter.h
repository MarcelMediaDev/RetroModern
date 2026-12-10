// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/GltfImporter.h
//  Description: Imports glTF 2.0 models (.gltf with external or embedded data, and binary .glb) with their node
//               hierarchy, base colour materials and textures (fastgltf).
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// The default scene's nodes become objects (a node whose mesh has several primitives gets a child per primitive).
// Materials keep the base colour, base colour texture and double-sidedness; everything else is drawn with the engine's
// lit shader. Primitives without normals get flat normals. Setting "scale" (default 1) multiplies every position.
class GltfImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "gltf";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Model; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override;
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm
