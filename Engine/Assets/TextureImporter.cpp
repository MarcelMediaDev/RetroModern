// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/TextureImporter.cpp
//  Description: PNG and JPEG decoding with stb_image, whose implementation is compiled in this file only.
// =====================================================================================================================

#include "Engine/Assets/TextureImporter.h"

#include "Engine/Core/FileSystem.h"

#include <array>
#include <climits>
#include <cstring>
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 3> kExtensions{".png", ".jpg", ".jpeg"};
constexpr std::array<ImportSettingInfo, 1> kSettings{ImportSettingInfo{.name = "srgb", .defaultValue = true}};

struct StbiDeleter
{
    void operator()(stbi_uc* pixels) const { stbi_image_free(pixels); }
};

} // namespace

std::span<const std::string_view> TextureImporter::extensions() const
{
    return kExtensions;
}

std::span<const ImportSettingInfo> TextureImporter::settings() const
{
    return kSettings;
}

Result<ImportedAsset> TextureImporter::import(const std::filesystem::path& source, const AssetMeta& meta) const
{
    const Result<std::string> bytes = readTextFile(source);
    if (!bytes)
    {
        return std::unexpected(bytes.error());
    }
    Result<TextureData> texture = decodeImage(*bytes, pathToUtf8(source), importSetting(meta.settings, "srgb", true));
    if (!texture)
    {
        return std::unexpected(texture.error());
    }
    ImportedAsset asset;
    asset.textures.push_back(ImportedTexture{.data = std::move(*texture)});
    return asset;
}

Result<TextureData> decodeImage(std::string_view bytes, std::string_view sourceName, bool srgb, uint32_t maxDimension)
{
    if (bytes.empty() || bytes.size() > static_cast<std::size_t>(INT_MAX))
    {
        return makeError(ErrorCode::ParseError, "{}: not a PNG or JPEG image (the file is empty or too large)",
                         sourceName);
    }
    int width = 0;
    int height = 0;
    int channels = 0;
    if (maxDimension &&
        (!stbi_info_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &width,
                                &height, &channels) ||
         static_cast<uint32_t>(width) > maxDimension || static_cast<uint32_t>(height) > maxDimension))
        return makeError(ErrorCode::ParseError, "{}: invalid image or dimensions above {}", sourceName, maxDimension);

    constexpr int kRgba = 4;
    const std::unique_ptr<stbi_uc, StbiDeleter> pixels(
        stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &width,
                              &height, &channels, kRgba));
    if (!pixels)
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable PNG or JPEG image ({})", sourceName,
                         stbi_failure_reason());
    }

    TextureData texture{.width = static_cast<uint32_t>(width), .height = static_cast<uint32_t>(height), .srgb = srgb};
    const std::size_t rowBytes = std::size_t{texture.width} * kRgba;
    texture.pixels.resize(rowBytes * texture.height);
    // stb_image gives the top row first; textures start at the bottom.
    for (uint32_t row = 0; row < texture.height; ++row)
    {
        std::memcpy(texture.pixels.data() + rowBytes * (texture.height - 1 - row), pixels.get() + rowBytes * row,
                    rowBytes);
    }
    return texture;
}

} // namespace rm
