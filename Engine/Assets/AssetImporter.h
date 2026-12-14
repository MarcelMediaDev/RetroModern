// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetImporter.h
//  Description: The interface every asset importer implements: which files it reads, its settings, and turning a
//               source file into CPU data the asset database uploads (textures, materials, meshes and a model's
//               objects) or keeps (a sound's format), with helpers shared by importers.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetMeta.h"
#include "Engine/Assets/FontFace.h"
#include "Engine/Audio/AudioDecoder.h"
#include "Engine/Core/Result.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rm
{

enum class AssetType : uint8_t
{
    Texture,
    Model,
    Audio,
    // An editable mesh written by the editor (.rmgeo).
    Geometry,
    Terrain,
    // A user material (.rmmat).
    Material,
    // A TrueType or OpenType font (.ttf, .otf).
    Font,
};

[[nodiscard]] std::string_view toString(AssetType type);

// Every part of an import has a key, unique within the import. The part with the empty key is the asset itself and
// gets the asset's GUID; the others get the GUID stored under their key in AssetMeta::subAssets (see PartKeys).
struct ImportedTexture
{
    std::string key;
    TextureData data;
};

struct ImportedMaterial
{
    std::string key;
    glm::vec4 baseColor{1.0f}; // linear
    // Index into ImportedAsset::textures.
    std::optional<std::size_t> baseColorTexture;
    // A texture registered by another asset (an image, or a model's part), when baseColorTexture is empty. The
    // material shows the missing texture while it is not registered, and is imported again when it is.
    Guid textureAsset;
    // The file names a base colour texture that could not be read; the material shows the missing texture.
    bool missingTexture = false;
    CullMode cullMode = CullMode::Back;
    std::string_view surfaceShader; // Built-in shader selected by the importer. Empty uses Lit/Standard.
};

struct ImportedMesh
{
    std::string key;
    MeshData data;
};

// One object of a model's hierarchy, with its transform relative to its parent. Nodes come after their parent.
struct ImportedNode
{
    std::string name;
    std::optional<std::size_t> parent;
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
    // Indices into ImportedAsset::meshes and ::materials. A mesh without a material uses the default material.
    std::optional<std::size_t> mesh;
    std::optional<std::size_t> material;
};

// What one source file turned into, before anything is uploaded.
struct ImportedAsset
{
    std::vector<ImportedTexture> textures;
    std::vector<ImportedMaterial> materials;
    std::vector<ImportedMesh> meshes;
    std::vector<ImportedNode> nodes;
    // The format of a sound asset; nothing is uploaded for it.
    std::optional<AudioInfo> audio;
    // The file of a font asset; nothing is uploaded for it (the interface draws its characters at the sizes it needs).
    FontData font;
    // The mesh of an editable-shape asset; nothing is uploaded for it.
    std::optional<geometry::PolyMesh> geometry;
    std::optional<geometry::Heightfield> terrain;
    // Other files the import read or looked for (material libraries, textures, buffers), including missing ones, so
    // the asset is imported again when one of them appears, changes or disappears.
    std::vector<std::filesystem::path> dependencies;
};

// Makes keys for the parts of an import from their names, so a part keeps its key (and GUID) when others are added or
// reordered: "mesh/Wheel", or "mesh#3" for a part without a name, or "mesh/Wheel#3" when the name is taken.
class PartKeys
{
public:
    [[nodiscard]] std::string make(std::string_view kind, std::string_view name, std::size_t index);

private:
    std::vector<std::string> m_used;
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

// `text` with the ASCII letters A-Z lowered (file extensions).
[[nodiscard]] std::string asciiLowercase(std::string_view text);

// The triangles of `mesh` with three vertices each, all facing the way the triangle faces (for files without normals,
// and the faceted low-poly look). Requires every index to be in range.
[[nodiscard]] MeshData withFlatNormals(const MeshData& mesh);

} // namespace rm
