// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/MaterialSerializer.cpp
//  Description: Implementation of rm.material reading and writing.
// =====================================================================================================================
#include "Engine/Serialization/MaterialSerializer.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/JsonDocument.h"

#include <array>

namespace rm
{

namespace
{

using detail::Json;

// Set by the v1 -> v2 migration only; deserializeMaterial() turns it into the texture GUID.
constexpr std::string_view kLegacyTexturePath = "legacyTexturePath";

// v1 named the image by its path. The path is kept for deserializeMaterial(), which can resolve it.
void textureByGuid(Json& data)
{
    if (const auto texture = data.find("texture"); texture != data.end())
    {
        if (texture->is_string() && !texture->get<std::string>().empty())
        {
            data[kLegacyTexturePath] = *texture;
        }
        data.erase("texture");
    }
}

constexpr std::array<detail::Migration, kMaterialFormatVersion - 1> kMaterialMigrations{textureByGuid};
constexpr detail::FileFormat kMaterialFile{kMaterialFormat, kMaterialFormatVersion, kMaterialMigrations};

} // namespace

std::string serializeMaterial(const MaterialFile& material)
{
    Json data = Json::object();
    data["baseColor"] = Json::array({material.baseColor.r, material.baseColor.g, material.baseColor.b});
    data["texture"] = material.texture.isValid() ? material.texture.toString() : std::string();
    data["doubleSided"] = material.doubleSided;
    return detail::documentToText(kMaterialFile, std::move(data));
}

Result<MaterialFile> deserializeMaterial(std::string_view text, std::string_view sourceName,
                                         const LegacyTextureResolver& resolveLegacy)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kMaterialFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    if (!data.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data: must be an object", sourceName);
    }

    MaterialFile material;
    if (const auto color = data.find("baseColor"); color != data.end())
    {
        bool valid = color->is_array() && color->size() == 3;
        for (std::size_t channel = 0; valid && channel < 3; ++channel)
        {
            const Json& value = (*color)[channel];
            valid = value.is_number() && value.get<double>() >= 0.0 && value.get<double>() <= 1.0;
            if (valid)
            {
                material.baseColor[static_cast<glm::length_t>(channel)] = value.get<float>();
            }
        }
        if (!valid)
        {
            return makeError(ErrorCode::ParseError,
                             "{}: /data/baseColor: must be three numbers from 0 to 1 (red, green, blue)", sourceName);
        }
    }
    if (const auto texture = data.find("texture"); texture != data.end())
    {
        const Result<Guid> id = texture->is_string() && !texture->get<std::string>().empty()
                                    ? Guid::parse(texture->get<std::string>())
                                    : Result<Guid>(Guid{});
        if (!texture->is_string() || !id)
        {
            return makeError(ErrorCode::ParseError, "{}: /data/texture: must be a GUID, or empty for none", sourceName);
        }
        material.texture = *id;
    }
    if (const auto legacy = data.find(kLegacyTexturePath); legacy != data.end() && legacy->is_string())
    {
        const std::string path = legacy->get<std::string>();
        material.texture = resolveLegacy ? resolveLegacy(path) : Guid{};
        if (!material.texture.isValid())
        {
            RM_LOG_WARN("Serialization", "{}: the image {} of this older material file is unknown; it shows no image",
                        sourceName, path);
        }
    }
    if (const auto sided = data.find("doubleSided"); sided != data.end())
    {
        if (!sided->is_boolean())
        {
            return makeError(ErrorCode::ParseError, "{}: /data/doubleSided: must be true or false", sourceName);
        }
        material.doubleSided = sided->get<bool>();
    }
    for (const auto& [field, value] : data.items())
    {
        if (field != "baseColor" && field != "texture" && field != "doubleSided" && field != kLegacyTexturePath)
        {
            RM_LOG_WARN("Serialization", "{}: /data/{}: unknown field, ignored", sourceName, field);
        }
    }
    return material;
}

Result<void> saveMaterial(const std::filesystem::path& path, const MaterialFile& material)
{
    return writeTextFileAtomically(path, serializeMaterial(material));
}

Result<MaterialFile> loadMaterial(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    const std::filesystem::path folder = path.parent_path();
    const auto resolve = [&folder](std::string_view image)
    {
        const Result<AssetMeta> meta = loadAssetMeta(metaPathFor(folder / pathFromUtf8(image)));
        return meta ? meta->id : Guid{};
    };
    return deserializeMaterial(*text, pathToUtf8(path), resolve);
}

} // namespace rm
