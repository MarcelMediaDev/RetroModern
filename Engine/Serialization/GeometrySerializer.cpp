// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/GeometrySerializer.cpp
//  Description: Reads and writes rm.geometry files.
// =====================================================================================================================

#include "Engine/Serialization/GeometrySerializer.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/Validate.h"
#include "Engine/Serialization/BinaryArray.h"

#include <array>
#include <bit>
#include <cstring>
#include <numeric>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::array<detail::Migration, kGeometryFormatVersion - 1> kGeometryMigrations{};
constexpr detail::FileFormat kGeometryFile{kGeometryFormat, kGeometryFormatVersion, kGeometryMigrations};
// Larger than any mesh geometry::validate accepts.
constexpr uint64_t kMaxEntries = 1U << 22U;

} // namespace

std::string serializeGeometry(const geometry::PolyMesh& mesh)
{
    std::vector<uint32_t> sizes;
    std::vector<uint8_t> slots;
    sizes.reserve(mesh.faces.size());
    slots.reserve(mesh.faces.size());
    for (const geometry::PolyFace& face : mesh.faces)
    {
        sizes.push_back(face.count);
        slots.push_back(face.slot);
    }
    Json data = Json::object();
    data["smoothAngleDegrees"] = mesh.smoothAngleDegrees;
    data["positions"] = detail::binaryArrayJson(mesh.positions); // glm::vec3 is three tightly packed floats
    data["faceSizes"] = detail::binaryArrayJson(sizes);
    data["faceSlots"] = detail::binaryArrayJson(slots);
    data["corners"] = detail::binaryArrayJson(mesh.corners);
    return detail::documentToText(kGeometryFile, std::move(data));
}

Result<geometry::PolyMesh> deserializeGeometry(std::string_view text, std::string_view sourceName)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kGeometryFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    if (!data.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data: must be an object", sourceName);
    }

    geometry::PolyMesh mesh;
    const auto angle = data.find("smoothAngleDegrees");
    if (angle == data.end() || !angle->is_number() || angle->get<double>() < 0.0 || angle->get<double>() > 180.0)
    {
        return makeError(ErrorCode::ParseError, "{}: /data/smoothAngleDegrees: must be a number from 0 to 180",
                         sourceName);
    }
    mesh.smoothAngleDegrees = angle->get<float>();

    Result<std::vector<glm::vec3>> positions = detail::readBinaryArray<glm::vec3>(data, "positions", sourceName, kMaxEntries);
    if (!positions)
    {
        return std::unexpected(positions.error());
    }
    const Result<std::vector<uint32_t>> sizes = detail::readBinaryArray<uint32_t>(data, "faceSizes", sourceName, kMaxEntries);
    if (!sizes)
    {
        return std::unexpected(sizes.error());
    }
    const Result<std::vector<uint8_t>> slots = detail::readBinaryArray<uint8_t>(data, "faceSlots", sourceName, kMaxEntries);
    if (!slots)
    {
        return std::unexpected(slots.error());
    }
    Result<std::vector<uint32_t>> corners = detail::readBinaryArray<uint32_t>(data, "corners", sourceName, kMaxEntries);
    if (!corners)
    {
        return std::unexpected(corners.error());
    }
    if (sizes->size() != slots->size())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/faceSlots: has {} entries but there are {} faces",
                         sourceName, slots->size(), sizes->size());
    }
    uint64_t total = 0;
    for (const uint32_t size : *sizes)
    {
        total += size;
    }
    if (total != corners->size())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/corners: has {} entries but the faces use {}", sourceName,
                         corners->size(), total);
    }

    mesh.positions = std::move(*positions);
    mesh.corners = std::move(*corners);
    uint32_t first = 0;
    for (std::size_t face = 0; face < sizes->size(); ++face)
    {
        mesh.faces.push_back(geometry::PolyFace{.first = first, .count = (*sizes)[face], .slot = (*slots)[face]});
        first += (*sizes)[face];
    }
    if (const Result<void> valid = geometry::validate(mesh); !valid)
    {
        return makeError(ErrorCode::ParseError, "{}: /data: {}", sourceName, valid.error().message);
    }
    for (const auto& [field, value] : data.items())
    {
        if (field != "smoothAngleDegrees" && field != "positions" && field != "faceSizes" && field != "faceSlots" &&
            field != "corners")
        {
            RM_LOG_WARN("Serialization", "{}: /data/{}: unknown field, ignored", sourceName, field);
        }
    }
    return mesh;
}

Result<void> saveGeometry(const std::filesystem::path& path, const geometry::PolyMesh& mesh)
{
    return writeTextFileAtomically(path, serializeGeometry(mesh));
}

Result<geometry::PolyMesh> loadGeometry(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeGeometry(*text, pathToUtf8(path));
}

} // namespace rm
