// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Scene/GeometryConversion.cpp
//  Description: Conversion of geometry-owned triangle meshes to renderer mesh data.
// =====================================================================================================================

#include "Engine/Scene/GeometryConversion.h"

#include "Engine/Core/Assert.h"

namespace rm
{

MeshData toMeshData(const geometry::TriangleMesh& mesh)
{
    RM_ASSERT(mesh.normals.size() == mesh.positions.size() && mesh.uvs.size() == mesh.positions.size(),
              "A triangle mesh has one normal and one UV per position");
    MeshData data;
    data.vertices.resize(mesh.positions.size());
    for (size_t i = 0; i < mesh.positions.size(); ++i)
    {
        data.vertices[i].position = mesh.positions[i];
        data.vertices[i].normal = mesh.normals[i];
        data.vertices[i].uv = mesh.uvs[i];
    }
    data.indices = mesh.indices;
    return data;
}

} // namespace rm
