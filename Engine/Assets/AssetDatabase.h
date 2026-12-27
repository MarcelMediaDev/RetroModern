// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetDatabase.h
//  Description: The assets of a project: finds the source files in its Assets folder, gives each a GUID through its
//               .meta sidecar, reports problems, imports the assets into the resource registry and keeps the object
//               hierarchy of imported models.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetImporter.h"
#include "Engine/Assets/AssetMeta.h"
#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Platform/DirectoryWatch.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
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
    // The source file could not be imported or uploaded. When it was imported before, that version stays in use.
    ImportFailed,
};

enum class AssetMetadataAccess : uint8_t
{
    Editable,
    ReadOnly,
    Runtime, // Read-only catalogue for scene-driven imports. Only resident assets participate in development reloads.
};

// One object of an imported model, with its transform relative to its parent.
struct ModelNode
{
    std::string name;
    // Index into ModelDescription::nodes; parents come before their children.
    std::optional<std::size_t> parent;
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
    // Registered resources; nil when the object has no mesh, or (for the material) uses the default material.
    Guid mesh;
    Guid material;
};

struct ModelDescription
{
    std::vector<ModelNode> nodes;
};

struct MaterialDescription
{
    glm::vec4 baseColor{1.0f}; // linear
    Guid texture;              // the registered texture it draws; nil for none
    bool doubleSided = false;
};

struct AssetProblem
{
    AssetProblemKind kind = AssetProblemKind::InvalidMeta;
    // Project-relative, like AssetRecord::path.
    std::string path;
    std::string message;

    bool operator==(const AssetProblem&) const = default;
};

struct AssetDependency
{
    // Project-relative like AssetRecord::path when inside the project, otherwise the full path.
    std::string path;
    // The file existed at the import.
    bool found = false;
};

class AssetDatabase
{
public:
    // Forgets the previous project's assets (call unload() first if they were imported) and scans
    // <projectRoot>/Assets: every file an importer reads becomes an asset. A file without a .meta file gets a new GUID
    // and a .meta file with the importer's default settings in Editable mode. ReadOnly skips sources missing metadata.
    // Problems are recorded and logged as warnings.
    void refresh(const std::filesystem::path& projectRoot, const ImporterRegistry& importers,
                 AssetMetadataAccess metadataAccess = AssetMetadataAccess::Editable);

    // Imports every asset and registers what it produced in `resources`: a texture asset under its GUID, a model's
    // meshes, materials and textures under the GUIDs its .meta file keeps for them (new parts get new GUIDs, saved to
    // the .meta file). Materials are drawn with "Lit/Standard"; one whose texture could not be read shows
    // builtin::kMissingTexture, as does a .rmmat material whose texture GUID is not registered. Material files are
    // imported after the other assets, so the textures they draw are there. An asset is registered completely or not
    // at all; failures are recorded as ImportFailed problems. Returns how many assets were imported.
    Result<std::vector<Guid>> importSceneAssets(std::string_view source, const ImporterRegistry& importers,
                                                 Renderer& renderer, ResourceRegistry& resources);

    uint32_t importAll(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources);

    // Hot reload, for polling: when a file in the Assets folder or a file an import depends on appeared, changed or
    // disappeared since the last call, scans again (as refresh() does) and brings the resources up to date. New assets
    // are imported and removed ones unregistered. An asset is imported again when its contents, its .meta file or a
    // file it depends on changed, or, after a failed import, when a file was added; its parts keep their GUIDs and
    // renderer handles (the renderer updates their contents), new parts are added and parts the source no longer has
    // are unregistered. Failed imports and failed multipart uploads keep the previous version. Problems already
    // reported are not logged again. A material that draws a texture of an asset imported again or removed is imported
    // again too. Returns the GUIDs of the assets that were imported, imported again or removed.
    std::vector<Guid> update(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources);

    // Removes every resource the database registered from `resources` and forgets the assets. The renderer resources
    // stay allocated, because the renderer cannot free them yet.
    void unload(ResourceRegistry& resources);

    [[nodiscard]] const std::vector<AssetRecord>& assets() const { return m_assets; }
    [[nodiscard]] const std::vector<AssetProblem>& problems() const { return m_problems; }
    [[nodiscard]] const AssetRecord* find(const Guid& id) const;
    [[nodiscard]] const AssetRecord* findByPath(std::string_view path) const;
    // The objects of an imported model asset, or null.
    [[nodiscard]] const ModelDescription* findModel(const Guid& id) const;
    // The format of an imported sound asset, or null.
    [[nodiscard]] const AudioInfo* findAudio(const Guid& id) const;
    // The mesh of an imported editable-shape asset, or null.
    [[nodiscard]] const geometry::PolyMesh* findGeometry(const Guid& id) const;
    [[nodiscard]] const geometry::Heightfield* findTerrain(const Guid& id) const;
    // What an imported material (a model's part or a .rmmat asset) was made from, by its GUID, or null.
    [[nodiscard]] const MaterialDescription* findMaterialDescription(const Guid& id) const;
    // The other files the asset's last import read or looked for (see ImportedAsset::dependencies).
    [[nodiscard]] std::vector<AssetDependency> dependencies(const Guid& id) const;

private:
    struct FileStamp
    {
        std::filesystem::file_time_type writeTime{};
        uintmax_t size = 0;
        bool exists = false;
#if defined(RM_ENABLE_ASSERTS)
        detail::FileRevision revision;
#endif

        bool operator==(const FileStamp&) const = default;
    };
    using FileListing = std::map<std::filesystem::path, FileStamp>;

    // What the last import attempt of an asset was made from, and what the last successful one registered.
    struct ImportState
    {
        std::string path;
        uint64_t contentHash = 0;
        AssetMeta meta;
        std::vector<std::pair<std::filesystem::path, FileStamp>> dependencies;
        std::vector<Guid> parts;
        // Textures of other assets that its materials draw (ImportedMaterial::textureAsset).
        std::vector<Guid> usedTextures;
        // An import succeeded; `parts`, `usedTextures` and `dependencies` are from the last one that did.
        bool hasVersion = false;
        bool failed = false;
        // The ImportFailed problem of the last attempt, reported again while the asset is not tried again.
        std::string failure;
    };

    [[nodiscard]] static FileStamp stampOf(const std::filesystem::path& path);
    [[nodiscard]] FileListing listFiles(std::error_code& error) const;
    [[nodiscard]] bool dependenciesChanged() const;
    void scan(const ImporterRegistry& importers);
#if defined(RM_ENABLE_ASSERTS)
    std::vector<Guid> updateResident(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources);
#endif
    [[nodiscard]] bool needsImport(const AssetRecord& asset, const IAssetImporter& importer, bool filesAdded) const;
    bool importOne(AssetRecord& asset, const ImporterRegistry& importers, Renderer& renderer,
                   ResourceRegistry& resources);
    Result<void> importAsset(AssetRecord& asset, const IAssetImporter& importer, Renderer& renderer,
                             ResourceRegistry& resources);
    void forget(const Guid& asset, ResourceRegistry& resources);
    void addProblem(AssetProblemKind kind, std::string path, std::string message);
    [[nodiscard]] std::string relativePath(const std::filesystem::path& path) const;

    std::filesystem::path m_root;
    AssetMetadataAccess m_metadataAccess = AssetMetadataAccess::Editable;
    std::vector<AssetRecord> m_assets;
    std::vector<AssetProblem> m_problems;
    // The problems of the scan before, so update() logs only new ones.
    std::vector<AssetProblem> m_reportedProblems;
    // The Assets folder as of the last scan or import, to see whether anything changed.
    FileListing m_files;
    // Content hashes by file, valid while the file's stamp is unchanged.
    std::map<std::filesystem::path, std::pair<FileStamp, uint64_t>> m_hashes;
    std::unordered_map<Guid, ImportState> m_imported;
    std::unordered_map<Guid, ModelDescription> m_models;
    std::unordered_map<Guid, AudioInfo> m_sounds;
    std::unordered_set<Guid> m_fonts; // registered in the ResourceRegistry
    std::unordered_map<Guid, geometry::PolyMesh> m_geometry;
    std::unordered_map<Guid, geometry::Heightfield> m_terrains;
    // By material part GUID.
    std::unordered_map<Guid, MaterialDescription> m_materials;
    ShaderHandle m_materialShader;
};

} // namespace rm
