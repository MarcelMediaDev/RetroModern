// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetDatabase.cpp
//  Description: Scanning a project's Assets folder, .meta handling, problem reports, importing, and importing again
//               when sources, settings or dependencies change.
// =====================================================================================================================

#include "Engine/Assets/AssetDatabase.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/MaterialSerializer.h"

#include <algorithm>
#include <format>
#include <system_error>
#include <thread>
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

void AssetDatabase::refresh(const std::filesystem::path& projectRoot, const ImporterRegistry& importers,
                            AssetMetadataAccess metadataAccess)
{
    m_root = projectRoot;
    m_metadataAccess = metadataAccess;
    m_hashes.clear();
    m_reportedProblems.clear();
    scan(importers);
    if (metadataAccess == AssetMetadataAccess::Runtime) return;
    std::error_code error;
    m_files = listFiles(error);
}

AssetDatabase::FileStamp AssetDatabase::stampOf(const std::filesystem::path& path)
{
    std::error_code error;
    FileStamp stamp{.writeTime = std::filesystem::last_write_time(path, error)};
    if (error)
    {
        return {};
    }
    stamp.size = std::filesystem::file_size(path, error);
    if (error)
    {
        return {};
    }
    stamp.exists = true;
#if defined(RM_ENABLE_ASSERTS)
    stamp.revision = detail::fileRevision(path);
#endif
    return stamp;
}

AssetDatabase::FileListing AssetDatabase::listFiles(std::error_code& error) const
{
    FileListing files;
    const std::filesystem::path folder = m_root / kAssetsFolder;
    if (m_root.empty() || !std::filesystem::is_directory(folder, error))
    {
        error.clear();
        return files;
    }
    for (auto entry = std::filesystem::recursive_directory_iterator(
             folder, std::filesystem::directory_options::skip_permission_denied, error);
         !error && entry != std::filesystem::recursive_directory_iterator(); entry.increment(error))
    {
        std::error_code entryError;
        if (!entry->is_regular_file(entryError))
        {
            continue;
        }
        FileStamp stamp{.writeTime = entry->last_write_time(entryError)};
        stamp.size = entry->file_size(entryError);
        stamp.exists = !entryError;
#if defined(RM_ENABLE_ASSERTS)
        stamp.revision = detail::fileRevision(entry->path());
#endif
        files.emplace(entry->path(), stamp);
    }
    return files;
}

bool AssetDatabase::dependenciesChanged() const
{
    return std::ranges::any_of(m_imported,
                               [](const auto& entry)
                               {
                                   return std::ranges::any_of(
                                       entry.second.dependencies, [](const auto& dependency)
                                       { return stampOf(dependency.first) != dependency.second; });
                               });
}

std::string AssetDatabase::relativePath(const std::filesystem::path& path) const
{
    const std::filesystem::path relative = path.lexically_relative(m_root);
    if (relative.empty() || *relative.begin() == "..")
    {
        return pathToUtf8(path);
    }
    const std::u8string text = relative.generic_u8string();
    return std::string(text.begin(), text.end());
}

void AssetDatabase::scan(const ImporterRegistry& importers)
{
    m_assets.clear();
    m_problems.clear();

    std::error_code error;
    const FileListing files = listFiles(error);
    if (error)
    {
        RM_LOG_WARN("Assets", "Could not read every folder in {}: {}", pathToUtf8(m_root / kAssetsFolder),
                    error.message());
    }
    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> metas;
    for (const auto& [path, stamp] : files)
    {
        if (path.extension() == kAssetMetaExtension)
        {
            metas.push_back(path);
        }
        else if (importers.findByExtension(pathToUtf8(path.extension())) != nullptr)
        {
            sources.push_back(path);
        }
    }

    for (const std::filesystem::path& meta : metas)
    {
        std::filesystem::path source = meta;
        source.replace_extension();
        if (m_metadataAccess != AssetMetadataAccess::Runtime && !std::filesystem::exists(source, error))
        {
            addProblem(
                AssetProblemKind::MissingSource, relativePath(meta),
                std::format("its asset {} is missing (moved or deleted outside the editor?)", relativePath(source)));
        }
    }

    std::map<std::filesystem::path, std::pair<FileStamp, uint64_t>> hashes;
    std::unordered_map<Guid, std::string> pathsById;
    std::unordered_map<uint64_t, std::string> pathsByHash;
    // Overlap independent sidecar reads on cold starts. Keep registration, diagnostics and GPU work ordered.
    std::vector<std::optional<Result<AssetMeta>>> catalogue;
    if (m_metadataAccess == AssetMetadataAccess::Runtime && sources.size() >= 64)
    {
        catalogue.resize(sources.size());
        const auto count = std::clamp(std::thread::hardware_concurrency(), 2u, 6u);
        std::vector<std::jthread> workers;
        for (unsigned lane = 0; lane < count; ++lane)
        {
            workers.emplace_back([&, lane, count]
            {
                for (size_t index = lane; index < sources.size(); index += count)
                {
                    const auto sidecar = metaPathFor(sources[index]);
                    if (files.contains(sidecar))
                    {
                        catalogue[index] = loadAssetMeta(sidecar);
                    }
                }
            });
        }
    }
    for (size_t index = 0; index < sources.size(); ++index)
    {
        const auto& source = sources[index];
        const std::string path = relativePath(source);
        const IAssetImporter& importer = *importers.findByExtension(pathToUtf8(source.extension()));
        const std::filesystem::path metaPath = metaPathFor(source);

        AssetMeta meta;
        if (files.contains(metaPath))
        {
            Result<AssetMeta> loaded = catalogue.empty() ? loadAssetMeta(metaPath) : std::move(*catalogue[index]);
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
            if (m_metadataAccess != AssetMetadataAccess::Editable)
            {
                addProblem(AssetProblemKind::InvalidMeta, path, "no .meta file; import the asset in the editor first");
                continue;
            }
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
        if (m_metadataAccess == AssetMetadataAccess::Runtime)
        {
            pathsById.emplace(meta.id, path);
            m_assets.push_back(AssetRecord{.id = meta.id, .path = path, .type = importer.type(), .meta = std::move(meta)});
            continue;
        }
        const FileStamp stamp = files.at(source);
        uint64_t hash = 0;
        if (const auto cached = m_hashes.find(source); cached != m_hashes.end() && cached->second.first == stamp)
        {
            hash = cached->second.second;
        }
        else
        {
            const Result<std::string> bytes = readTextFile(source);
            if (!bytes)
            {
                addProblem(AssetProblemKind::ImportFailed, path, bytes.error().message);
                continue;
            }
            hash = hashBytes(*bytes);
        }
        hashes.emplace(source, std::make_pair(stamp, hash));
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
    m_hashes = std::move(hashes);
#if defined(RM_ENABLE_ASSERTS)
    if (m_metadataAccess == AssetMetadataAccess::Runtime)
    {
        m_files = files;
    }
#endif
}

Result<std::vector<Guid>> AssetDatabase::importSceneAssets(std::string_view source, const ImporterRegistry& importers,
                                                            Renderer& renderer, ResourceRegistry& resources)
{
    // Include script property values and subasset GUIDs. A model owns all of its embedded parts.
    std::unordered_set<Guid> used;
    for (size_t i = 0; (i = source.find('"', i)) != std::string_view::npos; ++i)
    {
        constexpr size_t endOffset = Guid::kStringLength + 1;
        if (i + endOffset < source.size() && source[i + endOffset] == '"')
        {
            const auto value = source.substr(i + 1, Guid::kStringLength);
            if (value.find_first_not_of("0123456789abcdefABCDEF") == std::string_view::npos)
            {
                if (auto id = Guid::parse(value)) used.insert(*id);
            }
        }
    }
    for (const auto& asset : m_assets)
    {
        if (asset.type == AssetType::Material && used.contains(asset.id))
        {
            if (const auto cached = m_imported.find(asset.id); cached != m_imported.end() && cached->second.hasVersion)
                continue;
            const auto data = loadMaterial(m_root / pathFromUtf8(asset.path));
            if (!data) return std::unexpected(data.error());
            used.insert(data->texture);
        }
    }
    std::vector<Guid> added;
    for (const bool materials : {false, true})
    {
        for (auto& asset : m_assets)
        {
            if ((asset.type == AssetType::Material) != materials) continue;
            if (const auto cached = m_imported.find(asset.id); cached != m_imported.end() && cached->second.hasVersion)
                continue;
            if (!used.contains(asset.id) && !std::ranges::any_of(asset.meta.subAssets,
                    [&](const auto& part) { return used.contains(part.second); })) continue;
            if (!importOne(asset, importers, renderer, resources))
                return makeError(ErrorCode::InvalidArgument, "Could not import {}: {}", asset.path,
                                 m_imported.at(asset.id).failure);
            added.push_back(asset.id);
        }
    }
    RM_LOG_INFO("Assets", "Imported {} new assets from {} catalogued sources", added.size(), m_assets.size());
    return added;
}

uint32_t AssetDatabase::importAll(const ImporterRegistry& importers, Renderer& renderer, ResourceRegistry& resources)
{
    uint32_t imported = 0;
    for (const bool materials : {false, true})
    {
        for (AssetRecord& asset : m_assets)
        {
            if ((asset.type == AssetType::Material) == materials)
            {
                imported += importOne(asset, importers, renderer, resources) ? 1 : 0;
            }
        }
    }
    RM_LOG_INFO("Assets", "Imported {} of {} assets from {}", imported, m_assets.size(),
                pathToUtf8(m_root / kAssetsFolder));
    std::error_code error;
    m_files = listFiles(error);
    return imported;
}

#if defined(RM_ENABLE_ASSERTS)
std::vector<Guid> AssetDatabase::updateResident(const ImporterRegistry& importers, Renderer& renderer,
                                                 ResourceRegistry& resources)
{
    // The player never creates sidecars, unregisters a live resource or imports the whole project.
    // Keep the original catalogue authoritative until the project is reopened.
    m_reportedProblems = std::move(m_problems);
    m_problems.clear();
    std::vector<Guid> changed;
    for (const bool materials : {false, true})
    {
        for (auto& asset : m_assets)
        {
            const auto previous = m_imported.find(asset.id);
            if (previous == m_imported.end() || (asset.type == AssetType::Material) != materials)
            {
                continue;
            }
            const auto source = m_root / pathFromUtf8(asset.path);
            const auto sidecar = metaPathFor(source);
            const auto file = stampOf(source);
            const auto metaFile = stampOf(sidecar);
            const auto& state = previous->second;
            const bool dependencyChanged = std::ranges::any_of(
                state.dependencies, [](const auto& entry) { return stampOf(entry.first) != entry.second; });
            if (file == m_files[source] && metaFile == m_files[sidecar] && !dependencyChanged && !state.failed)
            {
                continue;
            }
            const auto meta = loadAssetMeta(sidecar);
            const auto* importer = importers.find(asset.meta.importer);
            if (!file.exists || !meta || !importer || meta->id != asset.id || meta->importer != asset.meta.importer ||
                meta->importerVersion > importer->version() || meta->subAssets != asset.meta.subAssets)
            {
                addProblem(AssetProblemKind::ImportFailed, asset.path,
                           "Missing source or incompatible sidecar. Restore the original GUIDs to reload.");
                continue;
            }
            AssetRecord candidate = asset;
            candidate.meta = *meta;
            if (importOne(candidate, importers, renderer, resources))
            {
                asset = std::move(candidate);
                m_files[source] = file;
                m_files[sidecar] = metaFile;
                changed.push_back(asset.id);
                RM_LOG_INFO("Assets", "Reloaded {}", asset.path);
            }
        }
    }
    return changed;
}
#endif

std::vector<Guid> AssetDatabase::update(const ImporterRegistry& importers, Renderer& renderer,
                                        ResourceRegistry& resources)
{
    std::vector<Guid> changed;
    std::error_code error;
    if (m_metadataAccess == AssetMetadataAccess::Runtime)
    {
#if defined(RM_ENABLE_ASSERTS)
        return updateResident(importers, renderer, resources);
#else
        return changed;
#endif
    }
    const FileListing files = m_root.empty() ? FileListing{} : listFiles(error);
    if (m_root.empty() || (files == m_files && !dependenciesChanged()))
    {
        return changed;
    }
    const bool filesAdded =
        std::ranges::any_of(files, [this](const auto& file) { return !m_files.contains(file.first); });

    m_reportedProblems = std::move(m_problems);
    scan(importers);
    std::vector<Guid> removed;
    for (const auto& [id, state] : m_imported)
    {
        if (find(id) == nullptr)
        {
            removed.push_back(id);
        }
    }
    // The resources that are new, changed or gone, so the materials drawing them can be updated.
    std::vector<Guid> touched;
    const auto touch = [this, &touched](const Guid& id)
    {
        touched.push_back(id);
        if (const auto state = m_imported.find(id); state != m_imported.end())
        {
            touched.insert(touched.end(), state->second.parts.begin(), state->second.parts.end());
        }
    };
    for (const Guid& id : removed)
    {
        RM_LOG_INFO("Assets", "Removed {}", m_imported.at(id).path);
        touch(id);
        forget(id, resources);
        changed.push_back(id);
    }
    for (AssetRecord& asset : m_assets)
    {
        const IAssetImporter* importer = importers.find(asset.meta.importer);
        if (importer != nullptr && !needsImport(asset, *importer, filesAdded))
        {
            if (const ImportState& state = m_imported.at(asset.id); state.failed)
            {
                addProblem(AssetProblemKind::ImportFailed, asset.path, state.failure);
            }
            continue;
        }
        const bool before = m_imported.contains(asset.id) && m_imported.at(asset.id).hasVersion;
        if (importOne(asset, importers, renderer, resources))
        {
            RM_LOG_INFO("Assets", "{} {}", before ? "Imported again:" : "Imported", asset.path);
            changed.push_back(asset.id);
            touch(asset.id);
        }
    }
    for (AssetRecord& asset : m_assets)
    {
        const auto state = m_imported.find(asset.id);
        if (state == m_imported.end() || std::ranges::contains(changed, asset.id) ||
            !std::ranges::any_of(state->second.usedTextures,
                                 [&touched](const Guid& id) { return std::ranges::contains(touched, id); }))
        {
            continue;
        }
        if (importOne(asset, importers, renderer, resources))
        {
            changed.push_back(asset.id);
        }
    }
    m_files = listFiles(error);
    return changed;
}

bool AssetDatabase::needsImport(const AssetRecord& asset, const IAssetImporter& importer, bool filesAdded) const
{
    const auto found = m_imported.find(asset.id);
    if (found == m_imported.end())
    {
        return true;
    }
    const ImportState& state = found->second;
    // A failed import may have needed a file that was missing, so a new file is a reason to try again.
    if ((state.failed && filesAdded) || state.contentHash != asset.contentHash || state.meta != asset.meta ||
        asset.meta.importerVersion != importer.version())
    {
        return true;
    }
    return std::ranges::any_of(state.dependencies,
                               [](const auto& dependency) { return stampOf(dependency.first) != dependency.second; });
}

bool AssetDatabase::importOne(AssetRecord& asset, const ImporterRegistry& importers, Renderer& renderer,
                              ResourceRegistry& resources)
{
    const IAssetImporter* importer = importers.find(asset.meta.importer);
    if (importer == nullptr)
    {
        addProblem(AssetProblemKind::ImportFailed, asset.path,
                   std::format("there is no {} importer", asset.meta.importer));
        return false;
    }
    const Result<void> result = importAsset(asset, *importer, renderer, resources);
    if (result)
    {
        return true;
    }
    // Tried again when the file, its .meta file or a file it used changes, or a file is added. The stamps are taken
    // again so a dependency that is still missing does not count as a change.
    ImportState& state = m_imported[asset.id];
    state.path = asset.path;
    state.contentHash = asset.contentHash;
    state.meta = asset.meta;
    state.failed = true;
    for (auto& [path, stamp] : state.dependencies)
    {
        stamp = stampOf(path);
    }
    state.failure = state.hasVersion ? std::format("{}; its previous import stays in use", result.error().message)
                                     : result.error().message;
    addProblem(AssetProblemKind::ImportFailed, asset.path, state.failure);
    return false;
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

    const auto previousState = m_imported.find(asset.id);
    const std::vector<Guid> noParts;
    const std::vector<Guid>& previousParts = previousState != m_imported.end() ? previousState->second.parts : noParts;
    const auto wasPart = [&previousParts](const Guid& id) { return std::ranges::contains(previousParts, id); };

    // GUIDs first: the asset's own for the empty key, the .meta file's (or new ones) for the parts.
    AssetMeta meta = asset.meta;
    std::unordered_map<std::string, Guid> ids;
    const auto idFor = [&](const std::string& key) -> Result<Guid>
    {
        Guid id = asset.id;
        if (!key.empty())
        {
            if (const auto known = meta.subAssets.find(key); known != meta.subAssets.end())
            {
                id = known->second;
            }
            else
            {
                if (m_metadataAccess != AssetMetadataAccess::Editable)
                {
                    return makeError(ErrorCode::InvalidArgument, "part \"{}\" has no GUID; reimport in the editor", key);
                }
                id = Guid::generate();
                meta.subAssets.emplace(key, id);
            }
        }
        if (!ids.emplace(key, id).second)
        {
            return makeError(ErrorCode::Internal, "the importer produced the part \"{}\" twice", key);
        }
        if (!wasPart(id) && (resources.findMesh(id).isValid() || resources.findMaterial(id).isValid() ||
                             resources.findTexture(id).isValid()))
        {
            return makeError(ErrorCode::InvalidArgument, "the GUID {} of \"{}\" is already used by another resource",
                             id.toString(), key.empty() ? asset.path : key);
        }
        return id;
    };
    const auto idsFor = [&idFor](const auto& parts) -> Result<std::vector<Guid>>
    {
        std::vector<Guid> result;
        for (const auto& part : parts)
        {
            const Result<Guid> id = idFor(part.key);
            if (!id)
            {
                return std::unexpected(id.error());
            }
            result.push_back(*id);
        }
        return result;
    };
    Result<std::vector<Guid>> textureIdsResult = idsFor(imported.textures);
    Result<std::vector<Guid>> materialIdsResult =
        textureIdsResult ? idsFor(imported.materials) : std::unexpected(textureIdsResult.error());
    Result<std::vector<Guid>> meshIdsResult =
        materialIdsResult ? idsFor(imported.meshes) : std::unexpected(materialIdsResult.error());
    if (!meshIdsResult)
    {
        return std::unexpected(meshIdsResult.error());
    }
    const std::vector<Guid>& textureIds = *textureIdsResult;
    const std::vector<Guid>& materialIds = *materialIdsResult;
    const std::vector<Guid>& meshIds = *meshIdsResult;
#if defined(RM_ENABLE_ASSERTS)
    if (m_metadataAccess == AssetMetadataAccess::Runtime && previousState != m_imported.end() &&
        previousState->second.hasVersion)
    {
        if (ids.size() != previousParts.size() ||
            std::ranges::any_of(ids, [&](const auto& part) { return !wasPart(part.second); }))
        {
            return makeError(ErrorCode::InvalidArgument, "Model parts changed. Reopen the project after reimport.");
        }
        for (const auto& material : imported.materials)
        {
            if (material.missingTexture ||
                (material.textureAsset.isValid() && !resources.findTexture(material.textureAsset).isValid()))
            {
                return makeError(ErrorCode::InvalidArgument, "Material texture is missing or not resident");
            }
        }
    }
#endif
    if (!imported.materials.empty() && !m_materialShader.isValid())
    {
        Result<ShaderHandle> shader = renderer.loadShader("Lit/Standard");
        if (!shader)
        {
            return std::unexpected(shader.error());
        }
        m_materialShader = *shader;
    }

    // Parts imported before are updated behind their handles, so everything that holds one shows the new version;
    // new parts are created. Nothing is registered until every upload succeeded.
    std::vector<TextureHandle> textures;
    std::vector<MaterialHandle> materials;
    std::vector<Guid> usedTextures;
    std::vector<MeshHandle> meshes;
    const auto upload = [&]() -> Result<void>
    {
        for (std::size_t index = 0; index < imported.textures.size(); ++index)
        {
            const TextureData& data = imported.textures[index].data;
            const TextureHandle existing =
                wasPart(textureIds[index]) ? resources.findTexture(textureIds[index]) : TextureHandle{};
            Result<TextureHandle> handle =
                existing.isValid() ? renderer.updateTexture(existing, data).transform([existing] { return existing; })
                                   : renderer.createTexture(data);
            if (!handle)
            {
                return std::unexpected(handle.error());
            }
            textures.push_back(*handle);
        }
        for (std::size_t index = 0; index < imported.materials.size(); ++index)
        {
            const ImportedMaterial& material = imported.materials[index];
            MaterialDesc desc{.shader = m_materialShader, .baseColor = material.baseColor, .cullMode = material.cullMode};
            if (!material.surfaceShader.empty())
            {
                const auto shader = renderer.loadShader(material.surfaceShader);
                if (!shader)
                {
                    return std::unexpected(shader.error());
                }
                desc.shader = *shader;
            }
            if (material.baseColorTexture)
            {
                desc.baseColorTexture = textures.at(*material.baseColorTexture);
            }
            else if (material.textureAsset.isValid())
            {
                const TextureHandle used = resources.findTexture(material.textureAsset);
                desc.baseColorTexture = used.isValid() ? used : resources.findTexture(builtin::kMissingTexture);
                usedTextures.push_back(material.textureAsset);
            }
            else if (material.missingTexture)
            {
                desc.baseColorTexture = resources.findTexture(builtin::kMissingTexture);
            }
            const MaterialHandle existing =
                wasPart(materialIds[index]) ? resources.findMaterial(materialIds[index]) : MaterialHandle{};
            Result<MaterialHandle> handle =
                existing.isValid() ? renderer.updateMaterial(existing, desc).transform([existing] { return existing; })
                                   : renderer.createMaterial(desc);
            if (!handle)
            {
                return std::unexpected(handle.error());
            }
            materials.push_back(*handle);
        }
        for (std::size_t index = 0; index < imported.meshes.size(); ++index)
        {
            const MeshData& data = imported.meshes[index].data;
            const MeshHandle existing = wasPart(meshIds[index]) ? resources.findMesh(meshIds[index]) : MeshHandle{};
            Result<MeshHandle> handle = existing.isValid()
                                            ? renderer.updateMesh(existing, data).transform([existing] { return existing; })
                                            : renderer.createMesh(data);
            if (!handle)
            {
                return std::unexpected(handle.error());
            }
            meshes.push_back(*handle);
        }
        return {};
    };
    if (!imported.textures.empty() || !imported.materials.empty() || !imported.meshes.empty())
    {
        if (auto uploaded = renderer.uploadBatch(upload); !uploaded)
        {
            return uploaded;
        }
    }

    ImportState state{.path = asset.path,
                      .contentHash = asset.contentHash,
                      .usedTextures = std::move(usedTextures),
                      .hasVersion = true};
    for (const Guid& id : previousParts)
    {
        if (!std::ranges::contains(textureIds, id) && !std::ranges::contains(materialIds, id) &&
            !std::ranges::contains(meshIds, id))
        {
            resources.remove(id);
            m_materials.erase(id);
        }
    }
    for (std::size_t index = 0; index < imported.materials.size(); ++index)
    {
        const ImportedMaterial& material = imported.materials[index];
        m_materials.insert_or_assign(materialIds[index],
                                     MaterialDescription{.baseColor = material.baseColor,
                                                         .texture = material.baseColorTexture
                                                                        ? textureIds.at(*material.baseColorTexture)
                                                                        : material.textureAsset,
                                                         .doubleSided = material.cullMode == CullMode::None});
    }
    for (std::size_t index = 0; index < textures.size(); ++index)
    {
        if (!resources.findTexture(textureIds[index]).isValid())
        {
            [[maybe_unused]] const Result<void> added = resources.addTexture(textureIds[index], textures[index]);
        }
    }
    for (std::size_t index = 0; index < materials.size(); ++index)
    {
        if (!resources.findMaterial(materialIds[index]).isValid())
        {
            [[maybe_unused]] const Result<void> added = resources.addMaterial(materialIds[index], materials[index]);
        }
    }
    for (std::size_t index = 0; index < meshes.size(); ++index)
    {
        // Registered again even when updated, so the registry keeps the new triangles.
        resources.remove(meshIds[index]);
        [[maybe_unused]] const Result<void> added =
            resources.addMesh(meshIds[index], meshes[index], imported.meshes[index].data);
    }
    state.parts.insert(state.parts.end(), textureIds.begin(), textureIds.end());
    state.parts.insert(state.parts.end(), materialIds.begin(), materialIds.end());
    state.parts.insert(state.parts.end(), meshIds.begin(), meshIds.end());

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
                                            .mesh = node.mesh ? meshIds.at(*node.mesh) : Guid(),
                                            .material = node.material ? materialIds.at(*node.material) : Guid()});
        }
        m_models.insert_or_assign(asset.id, std::move(model));
    }
    if (imported.audio)
    {
        m_sounds.insert_or_assign(asset.id, *imported.audio);
        resources.setSound(asset.id, SoundResource{.file = m_root / pathFromUtf8(asset.path), .info = *imported.audio});
    }
    if (imported.font)
    {
        m_fonts.insert(asset.id);
        resources.setFont(asset.id, FontResource{.data = imported.font});
    }
    if (imported.geometry)
    {
        m_geometry.insert_or_assign(asset.id, *imported.geometry);
    }
    if (imported.terrain)
    {
        m_terrains.insert_or_assign(asset.id, *imported.terrain);
    }
    for (const std::filesystem::path& dependency : imported.dependencies)
    {
        const std::filesystem::path path = dependency.lexically_normal();
        if (!std::ranges::contains(state.dependencies, path, &std::pair<std::filesystem::path, FileStamp>::first))
        {
            state.dependencies.emplace_back(path, stampOf(path));
        }
    }

    meta.importerVersion = importer.version();
    if (m_metadataAccess == AssetMetadataAccess::Editable && meta != asset.meta)
    {
        asset.meta = meta;
        if (const Result<void> saved = saveAssetMeta(metaPathFor(m_root / pathFromUtf8(asset.path)), asset.meta);
            !saved)
        {
            addProblem(AssetProblemKind::MetaNotSaved, asset.path,
                       std::format("its .meta file could not be updated, so the GUIDs of its new parts change the "
                                   "next time the project opens: {}",
                                   saved.error().message));
        }
    }
    state.meta = asset.meta;
    m_imported.insert_or_assign(asset.id, std::move(state));
    return {};
}

void AssetDatabase::forget(const Guid& asset, ResourceRegistry& resources)
{
    if (const auto found = m_imported.find(asset); found != m_imported.end())
    {
        for (const Guid& id : found->second.parts)
        {
            resources.remove(id);
            m_materials.erase(id);
        }
        m_imported.erase(found);
    }
    m_models.erase(asset);
    if (m_sounds.erase(asset) > 0)
    {
        resources.remove(asset);
    }
    if (m_fonts.erase(asset) > 0)
    {
        resources.remove(asset);
    }
    m_geometry.erase(asset);
    m_terrains.erase(asset);
}

void AssetDatabase::unload(ResourceRegistry& resources)
{
    for (const auto& [id, state] : m_imported)
    {
        for (const Guid& part : state.parts)
        {
            resources.remove(part);
        }
    }
    m_imported.clear();
    m_models.clear();
    for (const auto& [id, info] : m_sounds)
    {
        resources.remove(id);
    }
    m_sounds.clear();
    for (const Guid& id : m_fonts)
    {
        resources.remove(id);
    }
    m_fonts.clear();
    m_geometry.clear();
    m_terrains.clear();
    m_materials.clear();
    m_assets.clear();
    m_problems.clear();
    m_reportedProblems.clear();
    m_files.clear();
    m_hashes.clear();
    m_root.clear();
}

const ModelDescription* AssetDatabase::findModel(const Guid& id) const
{
    const auto found = m_models.find(id);
    return found == m_models.end() ? nullptr : &found->second;
}

const MaterialDescription* AssetDatabase::findMaterialDescription(const Guid& id) const
{
    const auto found = m_materials.find(id);
    return found == m_materials.end() ? nullptr : &found->second;
}

const AudioInfo* AssetDatabase::findAudio(const Guid& id) const
{
    const auto found = m_sounds.find(id);
    return found == m_sounds.end() ? nullptr : &found->second;
}

const geometry::Heightfield* AssetDatabase::findTerrain(const Guid& id) const
{
    const auto found = m_terrains.find(id);
    return found == m_terrains.end() ? nullptr : &found->second;
}

const geometry::PolyMesh* AssetDatabase::findGeometry(const Guid& id) const
{
    const auto found = m_geometry.find(id);
    return found == m_geometry.end() ? nullptr : &found->second;
}

std::vector<AssetDependency> AssetDatabase::dependencies(const Guid& id) const
{
    std::vector<AssetDependency> result;
    if (const auto found = m_imported.find(id); found != m_imported.end())
    {
        for (const auto& [path, stamp] : found->second.dependencies)
        {
            result.push_back(AssetDependency{.path = relativePath(path), .found = stamp.exists});
        }
    }
    return result;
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
    AssetProblem problem{.kind = kind, .path = std::move(path), .message = std::move(message)};
    if (!std::ranges::contains(m_reportedProblems, problem))
    {
        RM_LOG_WARN("Assets", "{}: {}", problem.path, problem.message);
    }
    m_problems.push_back(std::move(problem));
}

} // namespace rm
