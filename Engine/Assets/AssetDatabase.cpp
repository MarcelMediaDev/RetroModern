// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetDatabase.cpp
//  Description: Scanning a project's Assets folder, .meta handling, problem reports and importing.
// =====================================================================================================================

#include "Engine/Assets/AssetDatabase.h"

#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Serialization/AssetMetaSerializer.h"

#include <algorithm>
#include <format>
#include <system_error>
#include <unordered_map>

namespace rm
{

namespace
{

uint64_t hashBytes(std::string_view bytes)
{
    uint64_t hash = 14695981039346656037ULL;
    for (const char byte : bytes)
    {
        hash ^= static_cast<uint8_t>(byte);
        hash *= 1099511628211ULL;
    }
    return hash;
}

AssetMeta newMeta(const IAssetImporter& importer)
{
    AssetMeta meta{
        .id = Guid::generate(), .importer = std::string(importer.id()), .importerVersion = importer.version()};
    for (const ImportSettingInfo& setting : importer.settings())
    {
        meta.settings.emplace(setting.name, setting.defaultValue);
    }
    return meta;
}

void warnAboutSettings(const AssetMeta& meta, const IAssetImporter& importer, std::string_view path)
{
    for (const auto& [name, value] : meta.settings)
    {
        const auto info = std::ranges::find(importer.settings(), std::string_view(name), &ImportSettingInfo::name);
        if (info == importer.settings().end())
        {
            RM_LOG_WARN("Assets", "{}.meta: the {} importer has no setting \"{}\"; it is ignored", path, importer.id(),
                        name);
        }
        else if (info->defaultValue.index() != value.index())
        {
            RM_LOG_WARN("Assets", "{}.meta: the setting \"{}\" has the wrong type; its default is used", path, name);
        }
    }
}

} // namespace

void AssetDatabase::refresh(const std::filesystem::path& projectRoot, const ImporterRegistry& importers)
{
    m_root = projectRoot;
    m_assets.clear();
    m_problems.clear();

    const std::filesystem::path folder = projectRoot / kAssetsFolder;
    std::error_code error;
    if (!std::filesystem::is_directory(folder, error))
    {
        return;
    }

    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> metas;
    for (auto entry = std::filesystem::recursive_directory_iterator(
             folder, std::filesystem::directory_options::skip_permission_denied, error);
         !error && entry != std::filesystem::recursive_directory_iterator(); entry.increment(error))
    {
        if (!entry->is_regular_file(error))
        {
            continue;
        }
        const std::filesystem::path& path = entry->path();
        if (path.extension() == kAssetMetaExtension)
        {
            metas.push_back(path);
        }
        else if (importers.findByExtension(pathToUtf8(path.extension())) != nullptr)
        {
            sources.push_back(path);
        }
    }
    if (error)
    {
        RM_LOG_WARN("Assets", "Could not read every folder in {}: {}", pathToUtf8(folder), error.message());
    }
    std::ranges::sort(sources);
    std::ranges::sort(metas);

    const auto relative = [&projectRoot](const std::filesystem::path& path)
    {
        const std::u8string text = path.lexically_relative(projectRoot).generic_u8string();
        return std::string(text.begin(), text.end());
    };

    for (const std::filesystem::path& meta : metas)
    {
        std::filesystem::path source = meta;
        source.replace_extension();
        if (!std::filesystem::exists(source, error))
        {
            addProblem(AssetProblemKind::MissingSource, relative(meta),
                       std::format("its asset {} is missing (moved or deleted outside the editor?)", relative(source)));
        }
    }

    std::unordered_map<Guid, std::string> pathsById;
    std::unordered_map<uint64_t, std::string> pathsByHash;
    for (const std::filesystem::path& source : sources)
    {
        const std::string path = relative(source);
        const IAssetImporter& importer = *importers.findByExtension(pathToUtf8(source.extension()));
        const std::filesystem::path metaPath = metaPathFor(source);

        AssetMeta meta;
        if (std::filesystem::exists(metaPath, error))
        {
            Result<AssetMeta> loaded = loadAssetMeta(metaPath);
            if (!loaded)
            {
                addProblem(AssetProblemKind::InvalidMeta, path, loaded.error().message);
                continue;
            }
            meta = std::move(*loaded);
            if (meta.importer != importer.id())
            {
                addProblem(AssetProblemKind::WrongImporter, path,
                           std::format("its .meta file is for the {} importer, but the file needs the {} importer",
                                       meta.importer, importer.id()));
                continue;
            }
            if (meta.importerVersion > importer.version())
            {
                addProblem(AssetProblemKind::WrongImporter, path,
                           std::format("it was imported by a newer version of the {} importer ({}, this is {})",
                                       importer.id(), meta.importerVersion, importer.version()));
                continue;
            }
            warnAboutSettings(meta, importer, path);
        }
        else
        {
            meta = newMeta(importer);
            if (const Result<void> saved = saveAssetMeta(metaPath, meta); !saved)
            {
                addProblem(AssetProblemKind::MetaNotSaved, path, saved.error().message);
                continue;
            }
            RM_LOG_INFO("Assets", "New asset {}", path);
        }

        if (const auto other = pathsById.find(meta.id); other != pathsById.end())
        {
            addProblem(AssetProblemKind::DuplicateId, path,
                       std::format("its .meta file has the same GUID as {} (a copied .meta file?); delete this "
                                   "file's .meta file to give it a new GUID",
                                   other->second));
            continue;
        }
        const Result<std::string> bytes = readTextFile(source);
        if (!bytes)
        {
            addProblem(AssetProblemKind::ImportFailed, path, bytes.error().message);
            continue;
        }
        const uint64_t hash = hashBytes(*bytes);
        if (const auto other = pathsByHash.find(hash); other != pathsByHash.end())
        {
            addProblem(AssetProblemKind::DuplicateContent, path, std::format("it is a copy of {}", other->second));
        }
        else
        {
            pathsByHash.emplace(hash, path);
        }
        pathsById.emplace(meta.id, path);
        m_assets.push_back(AssetRecord{
            .id = meta.id, .path = path, .type = importer.type(), .meta = std::move(meta), .contentHash = hash});
    }
}

uint32_t AssetDatabase::importAll(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources)
{
    uint32_t imported = 0;
    for (AssetRecord& asset : m_assets)
    {
        const IAssetImporter* importer = importers.find(asset.meta.importer);
        if (importer == nullptr)
        {
            addProblem(AssetProblemKind::ImportFailed, asset.path,
                       std::format("there is no {} importer", asset.meta.importer));
            continue;
        }
        if (const Result<void> result = importAsset(asset, *importer, renderer, resources); !result)
        {
            addProblem(AssetProblemKind::ImportFailed, asset.path, result.error().message);
            continue;
        }
        ++imported;
    }
    RM_LOG_INFO("Assets", "Imported {} of {} assets from {}", imported, m_assets.size(),
                pathToUtf8(m_root / kAssetsFolder));
    return imported;
}

Result<void> AssetDatabase::importAsset(AssetRecord& asset, const IAssetImporter& importer, Renderer& renderer,
                                        ResourceRegistry& resources)
{
    Result<ImportedAsset> result = importer.import(m_root / pathFromUtf8(asset.path), asset.meta);
    if (!result)
    {
        return std::unexpected(result.error());
    }
    const ImportedAsset& imported = *result;

    // GUIDs first: the asset's own for the empty key, the .meta file's (or new ones) for the parts.
    bool newParts = false;
    std::unordered_map<std::string, Guid> ids;
    const auto idFor = [&](const std::string& key) -> Result<Guid>
    {
        Guid id = asset.id;
        if (!key.empty())
        {
            if (const auto known = asset.meta.subAssets.find(key); known != asset.meta.subAssets.end())
            {
                id = known->second;
            }
            else
            {
                id = Guid::generate();
                asset.meta.subAssets.emplace(key, id);
                newParts = true;
            }
        }
        if (!ids.emplace(key, id).second)
        {
            return makeError(ErrorCode::Internal, "the importer produced the part \"{}\" twice", key);
        }
        if (resources.findMesh(id).isValid() || resources.findMaterial(id).isValid() ||
            resources.findTexture(id).isValid())
        {
            return makeError(ErrorCode::InvalidArgument, "the GUID {} of \"{}\" is already used by another resource",
                             id.toString(), key.empty() ? asset.path : key);
        }
        return id;
    };

    // Upload everything before registering anything, so a failure registers nothing.
    std::vector<std::pair<Guid, TextureHandle>> textures;
    for (const ImportedTexture& texture : imported.textures)
    {
        const Result<Guid> id = idFor(texture.key);
        Result<TextureHandle> handle = id ? renderer.createTexture(texture.data) : std::unexpected(id.error());
        if (!handle)
        {
            return std::unexpected(handle.error());
        }
        textures.emplace_back(*id, *handle);
    }
    std::vector<std::pair<Guid, MaterialHandle>> materials;
    if (!imported.materials.empty() && !m_materialShader.isValid())
    {
        Result<ShaderHandle> shader = renderer.loadShader("Lit/Standard");
        if (!shader)
        {
            return std::unexpected(shader.error());
        }
        m_materialShader = *shader;
    }
    for (const ImportedMaterial& material : imported.materials)
    {
        MaterialDesc desc{.shader = m_materialShader, .baseColor = material.baseColor, .cullMode = material.cullMode};
        if (material.baseColorTexture)
        {
            desc.baseColorTexture = textures.at(*material.baseColorTexture).second;
        }
        const Result<Guid> id = idFor(material.key);
        Result<MaterialHandle> handle = id ? renderer.createMaterial(desc) : std::unexpected(id.error());
        if (!handle)
        {
            return std::unexpected(handle.error());
        }
        materials.emplace_back(*id, *handle);
    }
    std::vector<std::pair<Guid, MeshHandle>> meshes;
    for (const ImportedMesh& mesh : imported.meshes)
    {
        const Result<Guid> id = idFor(mesh.key);
        Result<MeshHandle> handle = id ? renderer.createMesh(mesh.data) : std::unexpected(id.error());
        if (!handle)
        {
            return std::unexpected(handle.error());
        }
        meshes.emplace_back(*id, *handle);
    }

    for (const auto& [id, handle] : textures)
    {
        [[maybe_unused]] const Result<void> added = resources.addTexture(id, handle);
        m_registered.push_back(id);
    }
    for (const auto& [id, handle] : materials)
    {
        [[maybe_unused]] const Result<void> added = resources.addMaterial(id, handle);
        m_registered.push_back(id);
    }
    for (std::size_t index = 0; index < meshes.size(); ++index)
    {
        [[maybe_unused]] const Result<void> added =
            resources.addMesh(meshes[index].first, meshes[index].second, imported.meshes[index].data);
        m_registered.push_back(meshes[index].first);
    }

    if (asset.type == AssetType::Model)
    {
        ModelDescription model;
        for (const ImportedNode& node : imported.nodes)
        {
            model.nodes.push_back(ModelNode{.name = node.name,
                                            .parent = node.parent,
                                            .position = node.position,
                                            .rotation = node.rotation,
                                            .scale = node.scale,
                                            .mesh = node.mesh ? meshes.at(*node.mesh).first : Guid(),
                                            .material = node.material ? materials.at(*node.material).first : Guid()});
        }
        m_models.insert_or_assign(asset.id, std::move(model));
    }
    if (imported.audio)
    {
        m_sounds.insert_or_assign(asset.id, *imported.audio);
    }

    if (newParts)
    {
        if (const Result<void> saved = saveAssetMeta(metaPathFor(m_root / pathFromUtf8(asset.path)), asset.meta);
            !saved)
        {
            addProblem(AssetProblemKind::MetaNotSaved, asset.path,
                       std::format("the GUIDs of its new parts could not be saved, so they change the next time the "
                                   "project opens: {}",
                                   saved.error().message));
        }
    }
    return {};
}

void AssetDatabase::unload(ResourceRegistry& resources)
{
    for (const Guid& id : m_registered)
    {
        resources.remove(id);
    }
    m_registered.clear();
    m_models.clear();
    m_sounds.clear();
    m_assets.clear();
    m_problems.clear();
    m_root.clear();
}

const ModelDescription* AssetDatabase::findModel(const Guid& id) const
{
    const auto found = m_models.find(id);
    return found == m_models.end() ? nullptr : &found->second;
}

const AudioInfo* AssetDatabase::findAudio(const Guid& id) const
{
    const auto found = m_sounds.find(id);
    return found == m_sounds.end() ? nullptr : &found->second;
}

const AssetRecord* AssetDatabase::find(const Guid& id) const
{
    const auto found = std::ranges::find(m_assets, id, &AssetRecord::id);
    return found == m_assets.end() ? nullptr : &*found;
}

const AssetRecord* AssetDatabase::findByPath(std::string_view path) const
{
    const auto found = std::ranges::find(m_assets, path, &AssetRecord::path);
    return found == m_assets.end() ? nullptr : &*found;
}

void AssetDatabase::addProblem(AssetProblemKind kind, std::string path, std::string message)
{
    RM_LOG_WARN("Assets", "{}: {}", path, message);
    m_problems.push_back(AssetProblem{.kind = kind, .path = std::move(path), .message = std::move(message)});
}

} // namespace rm
