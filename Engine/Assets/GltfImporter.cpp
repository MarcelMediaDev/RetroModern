// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/GltfImporter.cpp
//  Description: glTF and GLB reading with fastgltf, turned into meshes per primitive, materials, textures and the
//               default scene's node hierarchy.
// =====================================================================================================================

#include "Engine/Assets/GltfImporter.h"

#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"

#include <fastgltf/core.hpp>
#include <fastgltf/glm_element_traits.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

#include <array>
#include <format>
#include <map>
#include <utility>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 2> kExtensions{".gltf", ".glb"};
constexpr std::array<ImportSettingInfo, 1> kSettings{ImportSettingInfo{.name = "scale", .defaultValue = 1.0}};

class Converter
{
public:
    Converter(const fastgltf::Asset& gltf, std::filesystem::path folder, std::string sourceName, float scale,
              std::vector<std::filesystem::path> dependencies)
        : m_gltf(gltf)
        , m_folder(std::move(folder))
        , m_sourceName(std::move(sourceName))
        , m_scale(scale)
    {
        m_asset.dependencies = std::move(dependencies);
    }

    Result<void> convert()
    {
        if (m_gltf.scenes.empty())
        {
            return makeError(ErrorCode::ParseError, "{}: the file has no scene", m_sourceName);
        }
        const std::size_t scene = m_gltf.defaultScene.value_or(0);
        if (scene >= m_gltf.scenes.size())
        {
            return makeError(ErrorCode::ParseError, "{}: the default scene does not exist", m_sourceName);
        }
        m_visited.assign(m_gltf.nodes.size(), false);
        for (const std::size_t root : m_gltf.scenes[scene].nodeIndices)
        {
            if (Result<void> added = addNode(root, std::nullopt); !added)
            {
                return added;
            }
        }
        if (m_asset.meshes.empty())
        {
            return makeError(ErrorCode::ParseError, "{}: the default scene contains no triangles", m_sourceName);
        }
        return {};
    }

    [[nodiscard]] ImportedAsset take() { return std::move(m_asset); }

private:
    Result<void> addNode(std::size_t index, std::optional<std::size_t> parent)
    {
        if (index >= m_gltf.nodes.size() || m_visited[index])
        {
            return makeError(ErrorCode::ParseError, "{}: node {} does not exist or is used twice", m_sourceName, index);
        }
        m_visited[index] = true;
        const fastgltf::Node& node = m_gltf.nodes[index];

        ImportedNode imported{.parent = parent};
        if (const auto* trs = std::get_if<fastgltf::TRS>(&node.transform))
        {
            imported.position = glm::vec3(trs->translation[0], trs->translation[1], trs->translation[2]) * m_scale;
            imported.rotation = glm::quat(trs->rotation[3], trs->rotation[0], trs->rotation[1], trs->rotation[2]);
            imported.scale = glm::vec3(trs->scale[0], trs->scale[1], trs->scale[2]);
        }

        std::vector<std::pair<std::size_t, std::optional<std::size_t>>> parts;
        std::string meshName;
        if (node.meshIndex && *node.meshIndex < m_gltf.meshes.size())
        {
            const fastgltf::Mesh& mesh = m_gltf.meshes[*node.meshIndex];
            meshName = std::string(mesh.name);
            for (std::size_t primitive = 0; primitive < mesh.primitives.size(); ++primitive)
            {
                Result<std::optional<std::size_t>> converted = meshFor(*node.meshIndex, primitive);
                if (!converted)
                {
                    return std::unexpected(converted.error());
                }
                if (*converted)
                {
                    const auto& materialIndex = mesh.primitives[primitive].materialIndex;
                    parts.emplace_back(**converted,
                                       materialIndex ? materialFor(*materialIndex) : std::optional<std::size_t>());
                }
            }
        }
        imported.name = !node.name.empty()  ? std::string(node.name)
                        : !meshName.empty() ? meshName
                                            : std::format("Node {}", index);
        if (parts.size() == 1)
        {
            imported.mesh = parts.front().first;
            imported.material = parts.front().second;
        }
        const std::size_t added = m_asset.nodes.size();
        const std::string name = imported.name;
        m_asset.nodes.push_back(std::move(imported));
        if (parts.size() > 1)
        {
            for (std::size_t part = 0; part < parts.size(); ++part)
            {
                m_asset.nodes.push_back(ImportedNode{.name = std::format("{} ({})", name, part + 1),
                                                     .parent = added,
                                                     .mesh = parts[part].first,
                                                     .material = parts[part].second});
            }
        }
        for (const std::size_t child : node.children)
        {
            if (Result<void> childAdded = addNode(child, added); !childAdded)
            {
                return childAdded;
            }
        }
        return {};
    }

    const fastgltf::Accessor* accessor(const fastgltf::Primitive& primitive, std::string_view attribute,
                                       fastgltf::AccessorType type) const
    {
        const auto found = primitive.findAttribute(attribute);
        if (found == primitive.attributes.end() || found->accessorIndex >= m_gltf.accessors.size())
        {
            return nullptr;
        }
        const fastgltf::Accessor& result = m_gltf.accessors[found->accessorIndex];
        return result.type == type ? &result : nullptr;
    }

    // The mesh of one primitive, converted once; nothing for primitives that are not triangles.
    Result<std::optional<std::size_t>> meshFor(std::size_t meshIndex, std::size_t primitiveIndex)
    {
        const auto key = std::make_pair(meshIndex, primitiveIndex);
        if (const auto found = m_meshes.find(key); found != m_meshes.end())
        {
            return found->second;
        }
        const fastgltf::Mesh& mesh = m_gltf.meshes[meshIndex];
        const fastgltf::Primitive& primitive = mesh.primitives[primitiveIndex];
        const std::string name = mesh.primitives.size() == 1 || mesh.name.empty()
                                     ? std::string(mesh.name)
                                     : std::format("{}/{}", mesh.name, primitiveIndex);

        std::optional<std::size_t> result;
        const fastgltf::Accessor* positions = accessor(primitive, "POSITION", fastgltf::AccessorType::Vec3);
        if (primitive.type != fastgltf::PrimitiveType::Triangles || positions == nullptr ||
            !primitive.indicesAccessor || *primitive.indicesAccessor >= m_gltf.accessors.size())
        {
            RM_LOG_WARN("Assets", "{}: mesh \"{}\" primitive {} is left out (only triangles with positions are read)",
                        m_sourceName, mesh.name, primitiveIndex);
            m_meshes.emplace(key, result);
            return result;
        }

        MeshData data;
        data.vertices.resize(positions->count);
        fastgltf::iterateAccessorWithIndex<glm::vec3>(m_gltf, *positions, [&](glm::vec3 position, std::size_t i)
                                                      { data.vertices[i].position = position * m_scale; });
        const fastgltf::Accessor* normals = accessor(primitive, "NORMAL", fastgltf::AccessorType::Vec3);
        if (normals != nullptr && normals->count == positions->count)
        {
            fastgltf::iterateAccessorWithIndex<glm::vec3>(m_gltf, *normals, [&](glm::vec3 normal, std::size_t i)
                                                          { data.vertices[i].normal = normal; });
        }
        if (const fastgltf::Accessor* uvs = accessor(primitive, "TEXCOORD_0", fastgltf::AccessorType::Vec2);
            uvs != nullptr && uvs->count == positions->count)
        {
            // glTF's texture coordinates start at the top of the image, the engine's at the bottom.
            fastgltf::iterateAccessorWithIndex<glm::vec2>(m_gltf, *uvs, [&](glm::vec2 uv, std::size_t i)
                                                          { data.vertices[i].uv = {uv.x, 1.0f - uv.y}; });
        }
        if (const fastgltf::Accessor* colors = accessor(primitive, "COLOR_0", fastgltf::AccessorType::Vec4);
            colors != nullptr && colors->count == positions->count)
        {
            fastgltf::iterateAccessorWithIndex<glm::vec4>(m_gltf, *colors, [&](glm::vec4 color, std::size_t i)
                                                          { data.vertices[i].color = color; });
        }
        else if (const fastgltf::Accessor* rgb = accessor(primitive, "COLOR_0", fastgltf::AccessorType::Vec3);
                 rgb != nullptr && rgb->count == positions->count)
        {
            fastgltf::iterateAccessorWithIndex<glm::vec3>(m_gltf, *rgb, [&](glm::vec3 color, std::size_t i)
                                                          { data.vertices[i].color = glm::vec4(color, 1.0f); });
        }

        const fastgltf::Accessor& indices = m_gltf.accessors[*primitive.indicesAccessor];
        data.indices.resize(indices.count);
        bool inRange = true;
        fastgltf::iterateAccessorWithIndex<uint32_t>(m_gltf, indices,
                                                     [&](uint32_t index, std::size_t i)
                                                     {
                                                         inRange = inRange && index < positions->count;
                                                         data.indices[i] = index;
                                                     });
        if (!inRange || data.indices.size() % 3 != 0)
        {
            return makeError(ErrorCode::ParseError, "{}: mesh \"{}\" has indices that are out of range", m_sourceName,
                             mesh.name);
        }
        if (normals == nullptr || normals->count != positions->count)
        {
            data = withFlatNormals(data);
        }

        result = m_asset.meshes.size();
        m_asset.meshes.push_back(
            ImportedMesh{.key = m_keys.make("mesh", name, m_asset.meshes.size()), .data = std::move(data)});
        m_meshes.emplace(key, result);
        return result;
    }

    std::optional<std::size_t> materialFor(std::size_t index)
    {
        if (index >= m_gltf.materials.size())
        {
            return std::nullopt;
        }
        if (const auto found = m_materials.find(index); found != m_materials.end())
        {
            return found->second;
        }
        const fastgltf::Material& material = m_gltf.materials[index];
        const auto& factor = material.pbrData.baseColorFactor;
        ImportedMaterial imported{.key = m_keys.make("material", material.name, index),
                                  .baseColor = {factor[0], factor[1], factor[2], factor[3]},
                                  .cullMode = material.doubleSided ? CullMode::None : CullMode::Back};
        if (material.alphaMode != fastgltf::AlphaMode::Opaque)
        {
            RM_LOG_WARN("Assets", "{}: material \"{}\" is transparent in the file and is drawn opaque", m_sourceName,
                        material.name);
        }
        if (const auto& texture = material.pbrData.baseColorTexture;
            texture && texture->textureIndex < m_gltf.textures.size())
        {
            if (const auto& image = m_gltf.textures[texture->textureIndex].imageIndex; image)
            {
                imported.baseColorTexture = textureFor(*image);
                imported.missingTexture = !imported.baseColorTexture;
            }
        }
        const std::size_t result = m_asset.materials.size();
        m_asset.materials.push_back(std::move(imported));
        m_materials.emplace(index, result);
        return result;
    }

    std::optional<std::size_t> textureFor(std::size_t imageIndex)
    {
        if (const auto found = m_textures.find(imageIndex); found != m_textures.end())
        {
            return found->second;
        }
        std::optional<std::size_t> result;
        if (imageIndex < m_gltf.images.size())
        {
            const fastgltf::Image& image = m_gltf.images[imageIndex];
            const std::string name = image.name.empty() ? std::format("image {}", imageIndex) : std::string(image.name);
            const Result<std::string> bytes = imageBytes(image, name);
            Result<TextureData> decoded = bytes ? decodeImage(*bytes, name, true) : std::unexpected(bytes.error());
            if (decoded)
            {
                result = m_asset.textures.size();
                m_asset.textures.push_back(ImportedTexture{.key = m_keys.make("texture", image.name, imageIndex),
                                                           .data = std::move(*decoded)});
            }
            else
            {
                RM_LOG_WARN("Assets", "{}: a texture is left out: {}", m_sourceName, decoded.error().message);
            }
        }
        m_textures.emplace(imageIndex, result);
        return result;
    }

    Result<std::string> imageBytes(const fastgltf::Image& image, const std::string& name)
    {
        const auto inFile = [&name](std::span<const std::byte> bytes) -> Result<std::string>
        {
            if (bytes.empty())
            {
                return makeError(ErrorCode::ParseError, "{}: its data is not in the file", name);
            }
            return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        };
        return std::visit(
            fastgltf::visitor{
                [&](const auto&) { return inFile({}); },
                [&](const fastgltf::sources::Array& array) { return inFile({array.bytes.data(), array.bytes.size()}); },
                [&](const fastgltf::sources::BufferView& view)
                {
                    return inFile(view.bufferViewIndex < m_gltf.bufferViews.size()
                                      ? fastgltf::DefaultBufferDataAdapter{}(m_gltf, view.bufferViewIndex)
                                      : std::span<const std::byte>());
                },
                [&](const fastgltf::sources::URI& uri) -> Result<std::string>
                {
                    if (!uri.uri->isLocalPath())
                    {
                        return makeError(ErrorCode::ParseError, "{}: only files next to the model are read", name);
                    }
                    const std::filesystem::path path = m_folder / uri.uri->fspath();
                    m_asset.dependencies.push_back(path);
                    return readTextFile(path);
                },
            },
            image.data);
    }

    const fastgltf::Asset& m_gltf;
    std::filesystem::path m_folder;
    std::string m_sourceName;
    float m_scale;
    ImportedAsset m_asset;
    PartKeys m_keys;
    std::vector<bool> m_visited;
    std::map<std::pair<std::size_t, std::size_t>, std::optional<std::size_t>> m_meshes;
    std::map<std::size_t, std::size_t> m_materials;
    std::map<std::size_t, std::optional<std::size_t>> m_textures;
};

} // namespace

std::span<const std::string_view> GltfImporter::extensions() const
{
    return kExtensions;
}

std::span<const ImportSettingInfo> GltfImporter::settings() const
{
    return kSettings;
}

Result<ImportedAsset> GltfImporter::import(const std::filesystem::path& source, const AssetMeta& meta) const
{
    const std::string sourceName = pathToUtf8(source);
    fastgltf::Expected<fastgltf::GltfDataBuffer> data = fastgltf::GltfDataBuffer::FromPath(source);
    if (data.error() != fastgltf::Error::None)
    {
        return makeError(data.error() == fastgltf::Error::InvalidPath ? ErrorCode::NotFound : ErrorCode::IoError,
                         "{}: could not be read ({})", sourceName, fastgltf::getErrorMessage(data.error()));
    }
    fastgltf::Parser parser;
    // External buffers and images are read here rather than by fastgltf, so their paths are known and a missing image
    // leaves only its texture out.
    constexpr auto kOptions = fastgltf::Options::DecomposeNodeMatrices | fastgltf::Options::GenerateMeshIndices;
    const std::filesystem::path folder = source.parent_path();
    fastgltf::Expected<fastgltf::Asset> gltf = parser.loadGltf(data.get(), folder, kOptions);
    if (gltf.error() != fastgltf::Error::None)
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable glTF file ({})", sourceName,
                         fastgltf::getErrorMessage(gltf.error()));
    }
    std::vector<std::filesystem::path> dependencies;
    for (fastgltf::Buffer& buffer : gltf->buffers)
    {
        const auto* uri = std::get_if<fastgltf::sources::URI>(&buffer.data);
        if (uri == nullptr)
        {
            continue;
        }
        if (!uri->uri->isLocalPath())
        {
            return makeError(ErrorCode::ParseError, "{}: the buffer {} is not a file next to the model", sourceName,
                             uri->uri->string());
        }
        const std::filesystem::path path = folder / uri->uri->fspath();
        dependencies.push_back(path);
        const Result<std::string> bytes = readTextFile(path);
        if (!bytes)
        {
            return makeError(bytes.error().code, "{}: the buffer {} could not be read: {}", sourceName,
                             uri->uri->string(), bytes.error().message);
        }
        if (uri->fileByteOffset + buffer.byteLength > bytes->size())
        {
            return makeError(ErrorCode::ParseError, "{}: the buffer {} is shorter than the file says", sourceName,
                             uri->uri->string());
        }
        const auto* first = reinterpret_cast<const std::byte*>(bytes->data()) + uri->fileByteOffset;
        buffer.data = fastgltf::sources::Vector{.bytes = std::vector<std::byte>(first, first + buffer.byteLength)};
    }
    Converter converter(gltf.get(), folder, sourceName, static_cast<float>(importSetting(meta.settings, "scale", 1.0)),
                        std::move(dependencies));
    if (Result<void> converted = converter.convert(); !converted)
    {
        return std::unexpected(converted.error());
    }
    return converter.take();
}

} // namespace rm
