// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Assets/FontImporter.h
//  Description: Checks TrueType and OpenType font files and keeps their bytes for the interface to draw text with.
// =====================================================================================================================
#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Importing only checks the file and reads it; the database registers the bytes, and the interface draws the font's
// characters at the sizes it needs.
class FontImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "font";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Font; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm