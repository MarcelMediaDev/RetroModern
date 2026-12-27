// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/TextureImporter.h
//  Description: Imports PNG and JPEG images as RGBA8 textures (stb_image).
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Setting "srgb" (default true): the image holds colours. Set it false for data such as masks.
class TextureImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "texture";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Texture; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override;
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

// Decodes PNG or JPEG bytes into RGBA8 pixels with the bottom row first. `sourceName` is used in errors.
[[nodiscard]] Result<TextureData> decodeImage(std::string_view bytes, std::string_view sourceName, bool srgb,
                                               uint32_t maxDimension = 0);

} // namespace rm
