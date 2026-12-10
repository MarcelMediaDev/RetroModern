// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetDatabase.h
//  Description: The assets of a project: finds the source files in its Assets folder, gives each a GUID through its
//               .meta sidecar, reports problems, and imports the assets into the resource registry.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"
#include "Engine/Assets/AssetMeta.h"
#include "Engine/Core/Guid.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{

class ImporterRegistry;
class Renderer;
class ResourceRegistry;

inline constexpr std::string_view kAssetsFolder = "Assets";

struct AssetRecord
{
    Guid id;
    // Relative to the project's root folder with '/' separators, for example "Assets/Textures/crate.png".
    std::string path;
    AssetType type = AssetType::Texture;
    AssetMeta meta;
    // FNV-1a hash of the source file's bytes.
    uint64_t contentHash = 0;
};

enum class AssetProblemKind : uint8_t
{
    // The .meta file cannot be read; the asset is left out and the file is not changed.
    InvalidMeta,
    // A .meta file whose source file is gone.
    MissingSource,
    // The .meta file has the GUID of an asset found before it; the asset is left out.
    DuplicateId,
    // The file has the same contents as an asset found before it; both are kept.
    DuplicateContent,
    // The .meta file names another importer than the file's extension needs, or a newer importer version.
    WrongImporter,
    // A new .meta file could not be written; the asset is left out.
    MetaNotSaved,
    // The source file could not be imported or uploaded.
    ImportFailed,
};

struct AssetProblem
{
    AssetProblemKind kind = AssetProblemKind::InvalidMeta;
    // Project-relative, like AssetRecord::path.
    std::string path;
    std::string message;
};

class AssetDatabase
{
public:
    // Forgets the previous project's assets (call unload() first if they were imported) and scans
    // <projectRoot>/Assets: every file an importer reads becomes an asset. A file without a .meta file gets a new GUID
    // and a .meta file with the importer's default settings. Problems are recorded and logged as warnings.
    void refresh(const std::filesystem::path& projectRoot, const ImporterRegistry& importers);

    // Imports every asset and registers what it produced in `resources` under the asset's GUID. Assets that fail are
    // recorded as ImportFailed problems and registered as nothing. Returns how many assets were imported.
    uint32_t importAll(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources);

    // Removes every resource importAll() registered from `resources` and forgets the assets. The renderer resources
    // stay allocated, because the renderer cannot free them yet.
    void unload(ResourceRegistry& resources);

    [[nodiscard]] const std::vector<AssetRecord>& assets() const { return m_assets; }
    [[nodiscard]] const std::vector<AssetProblem>& problems() const { return m_problems; }
    [[nodiscard]] const AssetRecord* find(const Guid& id) const;
    [[nodiscard]] const AssetRecord* findByPath(std::string_view path) const;

private:
    void addProblem(AssetProblemKind kind, std::string path, std::string message);

    std::filesystem::path m_root;
    std::vector<AssetRecord> m_assets;
    std::vector<AssetProblem> m_problems;
    std::vector<Guid> m_registered;
};

} // namespace rm
