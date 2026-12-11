// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AudioImporter.h
//  Description: Checks WAV and OGG Vorbis sound files and reads their format (channels, sample rate, length).
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"

#include <string_view>

namespace rm
{

// Importing only checks the file and keeps its format; the database registers the file for AudioWorld, which plays it.
class AudioImporter final : public IAssetImporter
{
public:
    static constexpr std::string_view kId = "audio";

    [[nodiscard]] std::string_view id() const override { return kId; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] AssetType type() const override { return AssetType::Audio; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override;
    [[nodiscard]] std::span<const ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] Result<ImportedAsset> import(const std::filesystem::path& source,
                                               const AssetMeta& meta) const override;
};

} // namespace rm
