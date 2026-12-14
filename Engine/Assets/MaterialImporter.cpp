// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/MaterialImporter.cpp
//  Description: Implementation of the user material importer.
// =====================================================================================================================
#include "Engine/Assets/MaterialImporter.h"

#include "Engine/Serialization/MaterialSerializer.h"

#include <glm/common.hpp>
#include <glm/exponential.hpp>

#include <array>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 1> kExtensions{".rmmat"};

// sRGB to linear for one channel.
float linearOf(float value)
{
    return value <= 0.04045f ? value / 12.92f : glm::pow((value + 0.055f) / 1.055f, 2.4f);
}

} // namespace

std::span<const std::string_view> MaterialImporter::extensions() const
{
    return kExtensions;
}

std::span<const ImportSettingInfo> MaterialImporter::settings() const
{
    static constexpr std::array<ImportSettingInfo, 3> options{{{"water", false}, {"display", false}, {"wind", false}}};
    return options;
}

Result<ImportedAsset> MaterialImporter::import(const std::filesystem::path& source, const AssetMeta& meta) const
{
    Result<MaterialFile> file = loadMaterial(source);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    ImportedAsset asset;
    ImportedMaterial material{
        .key = {},
        .baseColor = {linearOf(file->baseColor.r), linearOf(file->baseColor.g), linearOf(file->baseColor.b), 1.0f},
        .textureAsset = file->texture,
        .cullMode = file->doubleSided ? CullMode::None : CullMode::Back};
    for (const auto& option : settings())
    {
        if (!importSetting(meta.settings, option.name, false))
        {
            continue;
        }
        if (!material.surfaceShader.empty())
        {
            return makeError(ErrorCode::ParseError, "Select just one material effect (water, display or wind)");
        }
        material.surfaceShader = option.name == "water" ? "Lit/Water"
                                 : option.name == "display" ? "Lit/Display" : "Lit/Wind";
    }
    asset.materials.push_back(std::move(material));
    return asset;
}

} // namespace rm
