// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ImporterRegistry.h
//  Description: The importers the asset database can use, looked up by file extension or importer id.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"
#include "Engine/Core/Result.h"

#include <memory>
#include <string_view>
#include <vector>

namespace rm
{

class ImporterRegistry
{
public:
    // Fails if the id is empty or taken, or an extension is not lowercase with a leading dot or belongs to another
    // importer.
    [[nodiscard]] Result<void> add(std::unique_ptr<IAssetImporter> importer);

    // The importer for a file extension such as ".PNG" (case does not matter), or null.
    [[nodiscard]] const IAssetImporter* findByExtension(std::string_view extension) const;
    [[nodiscard]] const IAssetImporter* find(std::string_view id) const;

private:
    std::vector<std::unique_ptr<IAssetImporter>> m_importers;
};

// Adds the engine's importers: textures (PNG, JPEG), models (OBJ, glTF, GLB), sounds (WAV, OGG) and fonts (TTF, OTF).
void registerBuiltinImporters(ImporterRegistry& registry);

} // namespace rm
