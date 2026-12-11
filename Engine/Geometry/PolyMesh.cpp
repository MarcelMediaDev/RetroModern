// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/PolyMesh.cpp
//  Description: Polygon mesh construction and measurements (face normals, bounds, volume, closedness).
// =====================================================================================================================

#include "Engine/Geometry/PolyMesh.h"

#include "Engine/Core/Assert.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <unordered_map>

namespace rm::geometry
{

uint32_t PolyMesh::addVertex(const glm::vec3& position)
{
    positions.push_back(position);
    return static_cast<uint32_t>(positions.size() - 1);
}

void PolyMesh::addFace(std::span<const uint32_t> loop, SurfaceSlot slot)
{
    RM_ASSERT(loop.size() >= 3, "A face needs at least three vertices");
    faces.push_back({.first = static_cast<uint32_t>(corners.size()),
                     .count = static_cast<uint32_t>(loop.size()),
                     .slot = static_cast<uint8_t>(slot)});
    corners.insert(corners.end(), loop.begin(), loop.end());
}

std::span<const uint32_t> PolyMesh::faceCorners(std::size_t face) const
{
    RM_ASSERT(face < faces.size(), "Face index out of range");
    const PolyFace& f = faces[face];
    return std::span<const uint32_t>(corners).subspan(f.first, f.count);
}

glm::vec3 faceAreaNormal(const PolyMesh& mesh, std::size_t face)
{
    const std::span<const uint32_t> loop = mesh.faceCorners(face);
    glm::dvec3 sum{0.0};
    for (std::size_t i = 0; i < loop.size(); ++i)
    {
        const glm::dvec3 current = mesh.positions[loop[i]];
        const glm::dvec3 next = mesh.positions[loop[(i + 1) % loop.size()]];
        sum.x += (current.y - next.y) * (current.z + next.z);
        sum.y += (current.z - next.z) * (current.x + next.x);
        sum.z += (current.x - next.x) * (current.y + next.y);
    }
    return glm::vec3(sum);
}

Bounds boundsOf(const PolyMesh& mesh)
{
    if (mesh.corners.empty())
    {
        return {};
    }
    Bounds bounds{.min = mesh.positions[mesh.corners.front()], .max = mesh.positions[mesh.corners.front()]};
    for (const uint32_t corner : mesh.corners)
    {
        bounds.min = glm::min(bounds.min, mesh.positions[corner]);
        bounds.max = glm::max(bounds.max, mesh.positions[corner]);
    }
    return bounds;
}

double signedVolume(const PolyMesh& mesh)
{
    // Sum of the signed volumes of the tetrahedra between the origin and a fan of triangles of every face.
    double volume = 0.0;
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        const glm::dvec3 origin = mesh.positions[loop[0]];
        for (std::size_t i = 1; i + 1 < loop.size(); ++i)
        {
            const glm::dvec3 b = mesh.positions[loop[i]];
            const glm::dvec3 c = mesh.positions[loop[i + 1]];
            volume += glm::dot(origin, glm::cross(b, c)) / 6.0;
        }
    }
    return volume;
}

bool isClosed(const PolyMesh& mesh)
{
    if (mesh.faces.empty())
    {
        return false;
    }
    // Counts how often each directed edge is used.
    std::unordered_map<uint64_t, int> uses;
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            const uint64_t key = (static_cast<uint64_t>(loop[i]) << 32) | loop[(i + 1) % loop.size()];
            ++uses[key];
        }
    }
    return std::ranges::all_of(uses,
                               [&uses](const auto& entry)
                               {
                                   const auto from = static_cast<uint32_t>(entry.first >> 32);
                                   const auto to = static_cast<uint32_t>(entry.first & 0xffffffffu);
                                   const uint64_t reverse = (static_cast<uint64_t>(to) << 32) | from;
                                   return entry.second == 1 && uses.contains(reverse) && uses.at(reverse) == 1;
                               });
}

} // namespace rm::geometry
