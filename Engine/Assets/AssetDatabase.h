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

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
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

    // Imports every asset and registers what it produced in `resources`: a texture asset under its GUID, a model's
    // meshes, materials and textures under the GUIDs its .meta file keeps for them (new parts get new GUIDs, saved to
    // the .meta file). Materials are drawn with "Lit/Standard". An asset is registered completely or not at all;
    // failures are recorded as ImportFailed problems. Returns how many assets were imported.
    uint32_t importAll(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources);

    // Removes every resource importAll() registered from `resources` and forgets the assets. The renderer resources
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

private:
    Result<void> importAsset(AssetRecord& asset, const IAssetImporter& importer, Renderer& renderer,
                             ResourceRegistry& resources);
    void addProblem(AssetProblemKind kind, std::string path, std::string message);

    std::filesystem::path m_root;
    std::vector<AssetRecord> m_assets;
    std::vector<AssetProblem> m_problems;
    std::vector<Guid> m_registered;
    std::unordered_map<Guid, ModelDescription> m_models;
    std::unordered_map<Guid, AudioInfo> m_sounds;
    ShaderHandle m_materialShader;
};

} // namespace rm
