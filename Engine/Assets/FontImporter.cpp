// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Assets/FontImporter.cpp
//  Description: Implementation of the font importer.
// =====================================================================================================================
#include "Engine/Assets/FontImporter.h"

#include "Engine/Assets/FontBaker.h"
#include "Engine/Core/FileSystem.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 2> kExtensions{".ttf", ".otf"};

} // namespace

std::span<const std::string_view> FontImporter::extensions() const
{
    return kExtensions;
}

Result<ImportedAsset> FontImporter::import(const std::filesystem::path& source, const AssetMeta& /*meta*/) const
{
    const Result<std::string> text = readTextFile(source);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    auto bytes = std::make_shared<std::vector<uint8_t>>(text->begin(), text->end());
    if (const Result<void> checked = checkFont(*bytes, pathToUtf8(source)); !checked)
    {
        return std::unexpected(checked.error());
    }
    ImportedAsset asset;
    asset.font = std::move(bytes);
    return asset;
}

} // namespace rm