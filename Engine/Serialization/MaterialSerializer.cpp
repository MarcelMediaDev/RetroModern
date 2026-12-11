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
#include "Engine/Serialization/JsonDocument.h"

#include <array>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::array<detail::Migration, kMaterialFormatVersion - 1> kMaterialMigrations{};
constexpr detail::FileFormat kMaterialFile{kMaterialFormat, kMaterialFormatVersion, kMaterialMigrations};

} // namespace

std::string serializeMaterial(const MaterialFile& material)
{
    Json data = Json::object();
    data["baseColor"] = Json::array({material.baseColor.r, material.baseColor.g, material.baseColor.b});
    data["texture"] = material.texture;
    data["doubleSided"] = material.doubleSided;
    return detail::documentToText(kMaterialFile, std::move(data));
}

Result<MaterialFile> deserializeMaterial(std::string_view text, std::string_view sourceName)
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
            return makeError(ErrorCode::ParseError, "{}: /data/baseColor: must be three numbers from 0 to 1 (red, green, blue)",
                             sourceName);
        }
    }
    if (const auto texture = data.find("texture"); texture != data.end())
    {
        if (!texture->is_string())
        {
            return makeError(ErrorCode::ParseError, "{}: /data/texture: must be text (a path), or empty", sourceName);
        }
        material.texture = texture->get<std::string>();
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
        if (field != "baseColor" && field != "texture" && field != "doubleSided")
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
    return deserializeMaterial(*text, pathToUtf8(path));
}

} // namespace rm