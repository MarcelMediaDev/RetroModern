// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/MaterialImporter.cpp
//  Description: Implementation of the user material importer.
// =====================================================================================================================
#include "Engine/Assets/MaterialImporter.h"

#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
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

Result<ImportedAsset> MaterialImporter::import(const std::filesystem::path& source, const AssetMeta& /*meta*/) const
{
    Result<MaterialFile> file = loadMaterial(source);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    ImportedAsset asset;
    ImportedMaterial material{.key = {},
                              .baseColor = {linearOf(file->baseColor.r), linearOf(file->baseColor.g),
                                            linearOf(file->baseColor.b), 1.0f},
                              .cullMode = file->doubleSided ? CullMode::None : CullMode::Back};
    if (!file->texture.empty())
    {
        const std::filesystem::path path = source.parent_path() / pathFromUtf8(file->texture);
        asset.dependencies.push_back(path);
        const Result<std::string> bytes = readTextFile(path);
        Result<TextureData> image =
            bytes ? decodeImage(*bytes, file->texture, true) : std::unexpected(bytes.error());
        if (image)
        {
            material.baseColorTexture = asset.textures.size();
            asset.textures.push_back(ImportedTexture{.key = "texture", .data = std::move(*image)});
        }
        else
        {
            RM_LOG_WARN("Assets", "{}: the texture {} cannot be used: {}", pathToUtf8(source), file->texture,
                        image.error().message);
            material.missingTexture = true;
        }
    }
    asset.materials.push_back(std::move(material));
    return asset;
}

} // namespace rm