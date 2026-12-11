// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/TerrainSerializer.cpp
//  Description: Implementation of the terrain file format.
// =====================================================================================================================
#include "Engine/Serialization/TerrainSerializer.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Serialization/BinaryArray.h"

#include <array>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::array<detail::Migration, kTerrainFormatVersion - 1> kTerrainMigrations{};
constexpr detail::FileFormat kTerrainFile{kTerrainFormat, kTerrainFormatVersion, kTerrainMigrations};
// More than the largest terrain's points.
constexpr uint64_t kMaxEntries = 1U << 20U;

} // namespace

std::string serializeTerrain(const geometry::Heightfield& field)
{
    Json data = Json::object();
    data["cells"] = field.cells;
    data["spacing"] = field.spacing;
    data["heights"] = detail::binaryArrayJson(field.heights);
    data["layers"] = detail::binaryArrayJson(field.layers);
    return detail::documentToText(kTerrainFile, std::move(data));
}

Result<geometry::Heightfield> deserializeTerrain(std::string_view text, std::string_view sourceName)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kTerrainFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    if (!data.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data: must be an object", sourceName);
    }

    geometry::Heightfield field;
    const auto cells = data.find("cells");
    if (cells == data.end() || !cells->is_number_unsigned() || cells->get<uint64_t>() < 1 ||
        cells->get<uint64_t>() > geometry::kMaxTerrainCells)
    {
        return makeError(ErrorCode::ParseError, "{}: /data/cells: must be a whole number from 1 to {}", sourceName,
                         geometry::kMaxTerrainCells);
    }
    field.cells = cells->get<uint32_t>();
    const auto spacing = data.find("spacing");
    if (spacing == data.end() || !spacing->is_number())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/spacing: must be a number", sourceName);
    }
    field.spacing = spacing->get<float>();

    Result<std::vector<float>> heights = detail::readBinaryArray<float>(data, "heights", sourceName, kMaxEntries);
    if (!heights)
    {
        return std::unexpected(heights.error());
    }
    Result<std::vector<uint8_t>> layers = detail::readBinaryArray<uint8_t>(data, "layers", sourceName, kMaxEntries);
    if (!layers)
    {
        return std::unexpected(layers.error());
    }
    field.heights = std::move(*heights);
    field.layers = std::move(*layers);
    if (const Result<void> valid = geometry::validateHeightfield(field); !valid)
    {
        return makeError(ErrorCode::ParseError, "{}: /data: {}", sourceName, valid.error().message);
    }
    for (const auto& [name, value] : data.items())
    {
        if (name != "cells" && name != "spacing" && name != "heights" && name != "layers")
        {
            RM_LOG_WARN("Serialization", "{}: /data/{}: unknown field, ignored", sourceName, name);
        }
    }
    return field;
}

Result<void> saveTerrain(const std::filesystem::path& path, const geometry::Heightfield& field)
{
    return writeTextFileAtomically(path, serializeTerrain(field));
}

Result<geometry::Heightfield> loadTerrain(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeTerrain(*text, pathToUtf8(path));
}

} // namespace rm