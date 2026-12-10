// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/AssetMetaSerializer.cpp
//  Description: rm.meta JSON writing, reading and validation.
// =====================================================================================================================

#include "Engine/Serialization/AssetMetaSerializer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Serialization/JsonDocument.h"

#include <array>
#include <limits>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::array<detail::Migration, kAssetMetaFormatVersion - 1> kAssetMetaMigrations{};
constexpr detail::FileFormat kAssetMetaFile{kAssetMetaFormat, kAssetMetaFormatVersion, kAssetMetaMigrations};

Result<Guid> readGuid(const Json& value, std::string_view pointer, std::string_view sourceName)
{
    if (!value.is_string())
    {
        return makeError(ErrorCode::ParseError, "{}: {}: must be a GUID (32 hex characters)", sourceName, pointer);
    }
    const Result<Guid> id = Guid::parse(value.get<std::string>());
    if (!id || !id->isValid())
    {
        return makeError(ErrorCode::ParseError, "{}: {}: must be a GUID (32 hex characters) other than zero",
                         sourceName, pointer);
    }
    return *id;
}

Result<void> readSettings(const Json& data, AssetMeta& meta, std::string_view sourceName)
{
    const auto settings = data.find("settings");
    if (settings == data.end())
    {
        return {};
    }
    if (!settings->is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/settings: must be an object", sourceName);
    }
    for (const auto& [name, value] : settings->items())
    {
        if (value.is_boolean())
        {
            meta.settings.emplace(name, value.get<bool>());
        }
        else if (value.is_number())
        {
            meta.settings.emplace(name, value.get<double>());
        }
        else
        {
            return makeError(ErrorCode::ParseError, "{}: /data/settings/{}: must be true, false or a number",
                             sourceName, name);
        }
    }
    return {};
}

Result<void> readSubAssets(const Json& data, AssetMeta& meta, std::string_view sourceName)
{
    const auto subAssets = data.find("subAssets");
    if (subAssets == data.end())
    {
        return {};
    }
    if (!subAssets->is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/subAssets: must be an object", sourceName);
    }
    for (const auto& [key, value] : subAssets->items())
    {
        const Result<Guid> id = readGuid(value, "/data/subAssets/" + key, sourceName);
        if (!id)
        {
            return std::unexpected(id.error());
        }
        meta.subAssets.emplace(key, *id);
    }
    return {};
}

} // namespace

std::filesystem::path metaPathFor(const std::filesystem::path& source)
{
    std::filesystem::path path = source;
    path += kAssetMetaExtension;
    return path;
}

std::string serializeAssetMeta(const AssetMeta& meta)
{
    RM_ASSERT(meta.id.isValid() && !meta.importer.empty(), "Saving a meta without a GUID or importer");
    Json data = Json::object();
    data["id"] = meta.id.toString();
    data["importer"] = meta.importer;
    data["importerVersion"] = meta.importerVersion;
    Json settings = Json::object();
    for (const auto& [name, value] : meta.settings)
    {
        std::visit([&settings, &name](const auto& setting) { settings[name] = setting; }, value);
    }
    data["settings"] = std::move(settings);
    Json subAssets = Json::object();
    for (const auto& [key, id] : meta.subAssets)
    {
        subAssets[key] = id.toString();
    }
    data["subAssets"] = std::move(subAssets);
    return detail::documentToText(kAssetMetaFile, std::move(data));
}

Result<AssetMeta> deserializeAssetMeta(std::string_view text, std::string_view sourceName)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kAssetMetaFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    if (!data.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data: must be an object", sourceName);
    }

    AssetMeta meta;
    const auto id = data.find("id");
    if (id == data.end())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/id: is missing", sourceName);
    }
    const Result<Guid> guid = readGuid(*id, "/data/id", sourceName);
    if (!guid)
    {
        return std::unexpected(guid.error());
    }
    meta.id = *guid;

    const auto importer = data.find("importer");
    if (importer == data.end() || !importer->is_string() || importer->get<std::string>().empty())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/importer: must be the name of an importer", sourceName);
    }
    meta.importer = importer->get<std::string>();

    const auto version = data.find("importerVersion");
    if (version == data.end() || !version->is_number_unsigned() ||
        version->get<uint64_t>() > std::numeric_limits<uint32_t>::max())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/importerVersion: must be a whole number of 0 or more",
                         sourceName);
    }
    meta.importerVersion = version->get<uint32_t>();

    if (Result<void> settings = readSettings(data, meta, sourceName); !settings)
    {
        return std::unexpected(settings.error());
    }
    if (Result<void> subAssets = readSubAssets(data, meta, sourceName); !subAssets)
    {
        return std::unexpected(subAssets.error());
    }
    for (const auto& [field, value] : data.items())
    {
        if (field != "id" && field != "importer" && field != "importerVersion" && field != "settings" &&
            field != "subAssets")
        {
            RM_LOG_WARN("Serialization", "{}: /data/{}: unknown field, ignored", sourceName, field);
        }
    }
    return meta;
}

Result<void> saveAssetMeta(const std::filesystem::path& path, const AssetMeta& meta)
{
    return writeTextFileAtomically(path, serializeAssetMeta(meta));
}

Result<AssetMeta> loadAssetMeta(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeAssetMeta(*text, pathToUtf8(path));
}

} // namespace rm
