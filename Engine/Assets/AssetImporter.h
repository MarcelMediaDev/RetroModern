// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetImporter.h
//  Description: The interface every asset importer implements: which files it reads, its settings, and turning a
//               source file into CPU data the asset database uploads.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetMeta.h"
#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

namespace rm
{

enum class AssetType : uint8_t
{
    Texture,
};

[[nodiscard]] std::string_view toString(AssetType type);

struct ImportedTexture
{
    TextureData data;
};

// What one source file turned into, before anything is uploaded.
struct ImportedAsset
{
    std::vector<ImportedTexture> textures;
};

struct ImportSettingInfo
{
    std::string_view name;
    ImportSettingValue defaultValue;
};

// Importers run only in the editor and tools. They read files and return data; they never touch the renderer or the
// resource registry, so a failed import changes nothing.
class IAssetImporter
{
public:
    virtual ~IAssetImporter() = default;

    // Stored in .meta files; never change it once released.
    [[nodiscard]] virtual std::string_view id() const = 0;
    // Increment when the same source and settings would import differently.
    [[nodiscard]] virtual uint32_t version() const = 0;
    [[nodiscard]] virtual AssetType type() const = 0;
    // Lowercase, with the dot (".png").
    [[nodiscard]] virtual std::span<const std::string_view> extensions() const = 0;
    // Every setting with its default; new .meta files are written with these.
    [[nodiscard]] virtual std::span<const ImportSettingInfo> settings() const = 0;

    // Fails with the file and the reason when `source` cannot be read or is not a valid file of this type.
    [[nodiscard]] virtual Result<ImportedAsset> import(const std::filesystem::path& source,
                                                       const AssetMeta& meta) const = 0;
};

// The setting `name` from `settings` when it has the type of `fallback`, otherwise `fallback`.
template <typename T>
[[nodiscard]] T importSetting(const ImportSettings& settings, std::string_view name, T fallback)
{
    const auto found = settings.find(name);
    if (found == settings.end())
    {
        return fallback;
    }
    const T* value = std::get_if<T>(&found->second);
    return value != nullptr ? *value : fallback;
}

} // namespace rm
