// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetMeta.h
//  Description: The contents of an asset's .meta sidecar file: its GUID, the importer that reads it and that
//               importer's settings, and the GUIDs of the assets made from its parts.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <variant>

namespace rm
{

using ImportSettingValue = std::variant<bool, double>;
// Setting name -> value. Sorted, so a .meta file is always written the same way.
using ImportSettings = std::map<std::string, ImportSettingValue, std::less<>>;

struct AssetMeta
{
    // Created once when the source file is first found; never regenerated.
    Guid id;
    // IAssetImporter::id() of the importer that reads the source file.
    std::string importer;
    // IAssetImporter::version() the asset was last imported with.
    uint32_t importerVersion = 0;
    ImportSettings settings;
    // Assets made from parts of the source (a model's meshes and materials) under a key the importer chooses, so they
    // keep their GUIDs when the source is imported again.
    std::map<std::string, Guid, std::less<>> subAssets;

    bool operator==(const AssetMeta&) const = default;
};

} // namespace rm
