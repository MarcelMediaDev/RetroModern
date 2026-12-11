// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AssetImporter.cpp
//  Description: Asset type names and the helpers shared by importers: part keys and flat normals.
// =====================================================================================================================

#include "Engine/Assets/AssetImporter.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cctype>
#include <format>

namespace rm
{

std::string_view toString(AssetType type)
{
    switch (type)
    {
    case AssetType::Texture:
        return "Texture";
    case AssetType::Model:
        return "Model";
    case AssetType::Audio:
        return "Audio";
    case AssetType::Geometry:
        return "Geometry";
    case AssetType::Terrain:
        return "Terrain";
    case AssetType::Material:
        return "Material";
    case AssetType::Font:
        return "Font";
    }
    return "Unknown";
}

std::string PartKeys::make(std::string_view kind, std::string_view name, std::size_t index)
{
    std::string key = name.empty() ? std::format("{}#{}", kind, index) : std::format("{}/{}", kind, name);
    if (std::ranges::contains(m_used, key))
    {
        key = std::format("{}/{}#{}", kind, name, index);
    }
    m_used.push_back(key);
    return key;
}

std::string asciiLowercase(std::string_view text)
{
    std::string result(text);
    std::ranges::transform(result, result.begin(), [](char character)
                           { return static_cast<char>(std::tolower(static_cast<unsigned char>(character))); });
    return result;
}

MeshData withFlatNormals(const MeshData& mesh)
{
    MeshData flat;
    flat.vertices.reserve(mesh.indices.size());
    flat.indices.reserve(mesh.indices.size());
    for (std::size_t first = 0; first + 2 < mesh.indices.size(); first += 3)
    {
        Vertex corners[3] = {mesh.vertices[mesh.indices[first]], mesh.vertices[mesh.indices[first + 1]],
                             mesh.vertices[mesh.indices[first + 2]]};
        const glm::vec3 normal =
            glm::cross(corners[1].position - corners[0].position, corners[2].position - corners[0].position);
        const float length = glm::length(normal);
        for (Vertex& corner : corners)
        {
            corner.normal = length > 0.0f ? normal / length : glm::vec3(0.0f, 1.0f, 0.0f);
            flat.indices.push_back(static_cast<uint32_t>(flat.vertices.size()));
            flat.vertices.push_back(corner);
        }
    }
    return flat;
}

} // namespace rm
