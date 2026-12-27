// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ResourceRegistry.cpp
//  Description: GUID to renderer handle lookup for meshes, materials and textures, and the CPU copies of mesh
//               triangles.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"

#include <glm/common.hpp>

#include <string_view>
#include <utility>

namespace rm
{

namespace
{

Result<void> checkRegistration(bool alreadyRegistered, const Guid& id, bool validHandle, std::string_view kind)
{
    if (!id.isValid())
    {
        return makeError(ErrorCode::InvalidArgument, "A {} cannot be registered under the nil GUID", kind);
    }
    if (!validHandle)
    {
        return makeError(ErrorCode::InvalidArgument, "Invalid {} handle for GUID {}", kind, id.toString());
    }
    if (alreadyRegistered)
    {
        return makeError(ErrorCode::InvalidArgument, "A {} is already registered under GUID {}", kind, id.toString());
    }
    return {};
}

MeshGeometry geometryOf(const MeshData& data)
{
    MeshGeometry geometry;
    geometry.positions.reserve(data.vertices.size());
    const bool keepScreenUvs = data.vertices.size() <= 4096;
    if (keepScreenUvs)
    {
        geometry.screenUvs.reserve(data.vertices.size());
    }
    for (const Vertex& vertex : data.vertices)
    {
        geometry.positions.push_back(vertex.position);
        if (keepScreenUvs)
        {
            geometry.screenUvs.push_back(vertex.uv);
        }
    }
    geometry.indices = data.indices;
    if (!geometry.positions.empty())
    {
        geometry.boundsMin = geometry.positions.front();
        geometry.boundsMax = geometry.positions.front();
        for (const glm::vec3& position : geometry.positions)
        {
            geometry.boundsMin = glm::min(geometry.boundsMin, position);
            geometry.boundsMax = glm::max(geometry.boundsMax, position);
        }
    }
    return geometry;
}

} // namespace

Result<void> ResourceRegistry::addMesh(const Guid& id, MeshHandle mesh, const MeshData& data)
{
    if (Result<void> valid = checkRegistration(m_meshes.contains(id), id, mesh.isValid(), "mesh"); !valid)
    {
        return valid;
    }
    MeshGeometry geometry = geometryOf(data);
    geometry.revision = ++m_meshRevisions;
    m_meshes.emplace(id, MeshEntry{.handle = mesh, .geometry = std::move(geometry)});
    return {};
}

Result<void> ResourceRegistry::addMaterial(const Guid& id, MaterialHandle material)
{
    if (Result<void> valid = checkRegistration(m_materials.contains(id), id, material.isValid(), "material"); !valid)
    {
        return valid;
    }
    m_materials.emplace(id, material);
    return {};
}

Result<void> ResourceRegistry::addTexture(const Guid& id, TextureHandle texture)
{
    if (Result<void> valid = checkRegistration(m_textures.contains(id), id, texture.isValid(), "texture"); !valid)
    {
        return valid;
    }
    m_textures.emplace(id, texture);
    return {};
}

void ResourceRegistry::setSound(const Guid& id, SoundResource sound)
{
    m_sounds.insert_or_assign(id, std::move(sound));
}

void ResourceRegistry::setFont(const Guid& id, FontResource font)
{
    m_fonts.insert_or_assign(id, std::move(font));
}

void ResourceRegistry::remove(const Guid& id)
{
    m_meshes.erase(id);
    m_materials.erase(id);
    m_textures.erase(id);
    m_sounds.erase(id);
    m_fonts.erase(id);
}

const SoundResource* ResourceRegistry::findSound(const Guid& id) const
{
    const auto found = m_sounds.find(id);
    return found == m_sounds.end() ? nullptr : &found->second;
}

const FontResource* ResourceRegistry::findFont(const Guid& id) const
{
    const auto found = m_fonts.find(id);
    return found == m_fonts.end() ? nullptr : &found->second;
}

MeshHandle ResourceRegistry::findMesh(const Guid& id) const
{
    const auto found = m_meshes.find(id);
    return found == m_meshes.end() ? MeshHandle{} : found->second.handle;
}

MaterialHandle ResourceRegistry::findMaterial(const Guid& id) const
{
    const auto found = m_materials.find(id);
    return found == m_materials.end() ? MaterialHandle{} : found->second;
}

TextureHandle ResourceRegistry::findTexture(const Guid& id) const
{
    const auto found = m_textures.find(id);
    return found == m_textures.end() ? TextureHandle{} : found->second;
}

const MeshGeometry* ResourceRegistry::findMeshGeometry(const Guid& id) const
{
    const auto found = m_meshes.find(id);
    return found == m_meshes.end() ? nullptr : &found->second.geometry;
}

} // namespace rm
