// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ObjImporter.cpp
//  Description: OBJ and MTL reading with tinyobjloader, turned into meshes per object and material.
// =====================================================================================================================

#include "Engine/Assets/ObjImporter.h"

#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"

#include <tiny_obj_loader.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <sstream>
#include <tuple>
#include <unordered_map>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 1> kExtensions{".obj"};
constexpr std::array<ImportSettingInfo, 1> kSettings{ImportSettingInfo{.name = "scale", .defaultValue = 1.0}};

// Reads .mtl files through std::filesystem, so paths outside the system code page work.
class MtlReader final : public tinyobj::MaterialReader
{
public:
    MtlReader(std::filesystem::path folder, std::vector<std::filesystem::path>& dependencies)
        : m_folder(std::move(folder))
        , m_dependencies(dependencies)
    {
    }

    bool operator()(const std::string& matId, std::vector<tinyobj::material_t>* materials,
                    std::map<std::string, int>* matMap, std::string* warn, std::string* err) override
    {
        const std::filesystem::path path = m_folder / pathFromUtf8(matId);
        m_dependencies.push_back(path);
        std::ifstream stream(path, std::ios::binary);
        if (!stream)
        {
            if (warn != nullptr)
            {
                *warn += "the material file " + matId + " was not found\n";
            }
            return false;
        }
        tinyobj::LoadMtl(matMap, materials, &stream, warn, err);
        m_textureFolder = path.parent_path();
        return true;
    }

    [[nodiscard]] const std::filesystem::path& textureFolder() const { return m_textureFolder; }

private:
    std::filesystem::path m_folder;
    std::vector<std::filesystem::path>& m_dependencies;
    std::filesystem::path m_textureFolder;
};

struct Part
{
    int material = -1;
    MeshData mesh;
    std::map<std::tuple<int, int, int>, uint32_t> corners;
    bool missingNormals = false;
};

struct Builder
{
    const tinyobj::attrib_t& attrib;
    const std::vector<tinyobj::material_t>& materials;
    std::filesystem::path textureFolder;
    std::string sourceName;
    float scale = 1.0f;
    ImportedAsset asset;
    PartKeys keys;
    std::unordered_map<int, std::size_t> materialIndices;
    std::unordered_map<std::string, std::optional<std::size_t>> textureIndices;

    std::optional<std::size_t> texture(const std::string& name)
    {
        std::string relative = name;
        std::ranges::replace(relative, '\\', '/');
        if (const auto found = textureIndices.find(relative); found != textureIndices.end())
        {
            return found->second;
        }
        std::optional<std::size_t> index;
        const std::filesystem::path path = textureFolder / pathFromUtf8(relative);
        asset.dependencies.push_back(path);
        const Result<std::string> bytes = readTextFile(path);
        Result<TextureData> image = bytes ? decodeImage(*bytes, relative, true) : std::unexpected(bytes.error());
        if (image)
        {
            index = asset.textures.size();
            asset.textures.push_back(ImportedTexture{.key = keys.make("texture", relative, asset.textures.size()),
                                                     .data = std::move(*image)});
        }
        else
        {
            RM_LOG_WARN("Assets", "{}: the texture {} is left out: {}", sourceName, relative, image.error().message);
        }
        textureIndices.emplace(relative, index);
        return index;
    }

    std::optional<std::size_t> material(int id)
    {
        if (id < 0 || static_cast<std::size_t>(id) >= materials.size())
        {
            return std::nullopt;
        }
        if (const auto found = materialIndices.find(id); found != materialIndices.end())
        {
            return found->second;
        }
        const tinyobj::material_t& source = materials[static_cast<std::size_t>(id)];
        ImportedMaterial imported{.key = keys.make("material", source.name, static_cast<std::size_t>(id)),
                                  .baseColor = {source.diffuse[0], source.diffuse[1], source.diffuse[2], 1.0f}};
        if (!source.diffuse_texname.empty())
        {
            imported.baseColorTexture = texture(source.diffuse_texname);
            imported.missingTexture = !imported.baseColorTexture;
        }
        const std::size_t index = asset.materials.size();
        asset.materials.push_back(std::move(imported));
        materialIndices.emplace(id, index);
        return index;
    }

    Result<void> addCorner(Part& part, const tinyobj::index_t& index)
    {
        const std::size_t positions = attrib.vertices.size() / 3;
        const std::size_t normals = attrib.normals.size() / 3;
        const std::size_t uvs = attrib.texcoords.size() / 2;
        if (index.vertex_index < 0 || static_cast<std::size_t>(index.vertex_index) >= positions ||
            index.normal_index >= static_cast<int>(normals) || index.texcoord_index >= static_cast<int>(uvs))
        {
            return makeError(ErrorCode::ParseError, "{}: a face refers to a vertex that does not exist", sourceName);
        }
        part.missingNormals = part.missingNormals || index.normal_index < 0;
        const auto key = std::make_tuple(index.vertex_index, index.normal_index, index.texcoord_index);
        if (const auto found = part.corners.find(key); found != part.corners.end())
        {
            part.mesh.indices.push_back(found->second);
            return {};
        }
        Vertex vertex;
        const auto v = static_cast<std::size_t>(index.vertex_index);
        vertex.position =
            glm::vec3(attrib.vertices[3 * v], attrib.vertices[3 * v + 1], attrib.vertices[3 * v + 2]) * scale;
        if (index.normal_index >= 0)
        {
            const auto n = static_cast<std::size_t>(index.normal_index);
            vertex.normal = glm::vec3(attrib.normals[3 * n], attrib.normals[3 * n + 1], attrib.normals[3 * n + 2]);
        }
        if (index.texcoord_index >= 0)
        {
            const auto t = static_cast<std::size_t>(index.texcoord_index);
            vertex.uv = glm::vec2(attrib.texcoords[2 * t], attrib.texcoords[2 * t + 1]);
        }
        const auto added = static_cast<uint32_t>(part.mesh.vertices.size());
        part.mesh.vertices.push_back(vertex);
        part.mesh.indices.push_back(added);
        part.corners.emplace(key, added);
        return {};
    }

    Result<void> addShape(const tinyobj::shape_t& shape, std::string_view fallbackName)
    {
        std::vector<Part> parts;
        const std::vector<tinyobj::index_t>& indices = shape.mesh.indices;
        for (std::size_t face = 0; face * 3 + 2 < indices.size(); ++face)
        {
            const int materialId = face < shape.mesh.material_ids.size() ? shape.mesh.material_ids[face] : -1;
            auto part = std::ranges::find(parts, materialId, &Part::material);
            if (part == parts.end())
            {
                parts.push_back(Part{.material = materialId});
                part = std::prev(parts.end());
            }
            for (std::size_t corner = 0; corner < 3; ++corner)
            {
                if (Result<void> added = addCorner(*part, indices[face * 3 + corner]); !added)
                {
                    return added;
                }
            }
        }
        if (parts.empty())
        {
            return {};
        }

        const std::string name = shape.name.empty() ? std::string(fallbackName) : shape.name;
        const std::size_t node = asset.nodes.size();
        asset.nodes.push_back(ImportedNode{.name = name});
        for (Part& part : parts)
        {
            const std::string materialName =
                part.material >= 0 && static_cast<std::size_t>(part.material) < materials.size()
                    ? materials[static_cast<std::size_t>(part.material)].name
                    : std::string("Default");
            const std::string partName = parts.size() == 1 ? name : name + " (" + materialName + ")";
            ImportedMesh mesh{.key = keys.make("mesh", partName, asset.meshes.size()),
                              .data = part.missingNormals ? withFlatNormals(part.mesh) : std::move(part.mesh)};
            const std::size_t meshIndex = asset.meshes.size();
            asset.meshes.push_back(std::move(mesh));
            if (parts.size() == 1)
            {
                asset.nodes[node].mesh = meshIndex;
                asset.nodes[node].material = material(part.material);
            }
            else
            {
                asset.nodes.push_back(ImportedNode{
                    .name = partName, .parent = node, .mesh = meshIndex, .material = material(part.material)});
            }
        }
        return {};
    }
};

} // namespace

std::span<const std::string_view> ObjImporter::extensions() const
{
    return kExtensions;
}

std::span<const ImportSettingInfo> ObjImporter::settings() const
{
    return kSettings;
}

Result<ImportedAsset> ObjImporter::import(const std::filesystem::path& source, const AssetMeta& meta) const
{
    const std::string sourceName = pathToUtf8(source);
    const Result<std::string> text = readTextFile(source);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    std::istringstream stream(*text);
    std::vector<std::filesystem::path> mtlFiles;
    MtlReader mtlReader(source.parent_path(), mtlFiles);
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warnings;
    std::string errors;
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warnings, &errors, &stream, &mtlReader, true, false))
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable OBJ file ({})", sourceName,
                         errors.empty() ? warnings : errors);
    }
    if (!warnings.empty())
    {
        std::erase(warnings, '\r');
        while (warnings.ends_with('\n'))
        {
            warnings.pop_back();
        }
        RM_LOG_WARN("Assets", "{}: {}", sourceName, warnings);
    }

    Builder builder{.attrib = attrib,
                    .materials = materials,
                    .textureFolder =
                        mtlReader.textureFolder().empty() ? source.parent_path() : mtlReader.textureFolder(),
                    .sourceName = sourceName,
                    .scale = static_cast<float>(importSetting(meta.settings, "scale", 1.0))};
    builder.asset.dependencies = std::move(mtlFiles);
    const std::string fallbackName = pathToUtf8(source.stem());
    for (const tinyobj::shape_t& shape : shapes)
    {
        if (Result<void> added = builder.addShape(shape, fallbackName); !added)
        {
            return std::unexpected(added.error());
        }
    }
    if (builder.asset.meshes.empty())
    {
        return makeError(ErrorCode::ParseError, "{}: the file contains no triangles", sourceName);
    }
    return std::move(builder.asset);
}

} // namespace rm
