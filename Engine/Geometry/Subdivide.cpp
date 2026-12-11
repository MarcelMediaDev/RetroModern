// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Subdivide.cpp
//  Description: Implementation of face subdivision.
// =====================================================================================================================
#include "Engine/Geometry/Subdivide.h"

#include "Engine/Geometry/Triangulate.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm::geometry
{

namespace
{

constexpr int kMaxRounds = 6;

uint64_t edgeKey(uint32_t a, uint32_t b)
{
    return (static_cast<uint64_t>(std::min(a, b)) << 32U) | std::max(a, b);
}

// Whether no corner of the face turns against its normal; straight corners count as convex.
bool isConvex(const PolyMesh& mesh, std::size_t face)
{
    const std::span<const uint32_t> corners = mesh.faceCorners(face);
    const glm::vec3 normal = faceAreaNormal(mesh, face);
    const std::size_t count = corners.size();
    for (std::size_t i = 0; i < count; ++i)
    {
        const glm::vec3& before = mesh.positions[corners[(i + count - 1) % count]];
        const glm::vec3& at = mesh.positions[corners[i]];
        const glm::vec3& after = mesh.positions[corners[(i + 1) % count]];
        if (glm::dot(glm::cross(at - before, after - at), normal) < 0.0f)
        {
            return false;
        }
    }
    return true;
}

// How many faces subdividing the face makes: one per corner, or three per triangle of a face that is not convex.
std::size_t piecesOf(const PolyMesh& mesh, std::size_t face)
{
    const std::size_t corners = mesh.faces[face].count;
    return isConvex(mesh, face) ? corners : 3 * (corners - 2);
}

} // namespace

PolyMesh subdivideFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces)
{
    PolyMesh result;
    result.smoothAngleDegrees = mesh.smoothAngleDegrees;
    result.positions = mesh.positions;
    const std::unordered_set<uint32_t> split(faces.begin(), faces.end());

    // A point in the middle of every edge of a split face, shared with the face on the other side.
    std::unordered_map<uint64_t, uint32_t> middles;
    const auto middle = [&](uint32_t a, uint32_t b)
    {
        const auto [found, added] = middles.try_emplace(edgeKey(a, b), 0U);
        if (added)
        {
            found->second = result.addVertex((mesh.positions[a] + mesh.positions[b]) * 0.5f);
        }
        return found->second;
    };
    for (const uint32_t face : faces)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            middle(loop[i], loop[(i + 1) % loop.size()]);
        }
    }

    // A quad from every corner to the middle of the loop. Only right for a convex loop: the middle of a wall face with
    // a door lies in the doorway.
    const auto splitAround = [&](std::span<const uint32_t> corners, SurfaceSlot slot)
    {
        glm::vec3 centre(0.0f);
        for (const uint32_t corner : corners)
        {
            centre += mesh.positions[corner];
        }
        const uint32_t centreIndex = result.addVertex(centre / static_cast<float>(corners.size()));
        for (std::size_t i = 0; i < corners.size(); ++i)
        {
            const uint32_t previous = corners[(i + corners.size() - 1) % corners.size()];
            const uint32_t next = corners[(i + 1) % corners.size()];
            const std::array<uint32_t, 4> quad{corners[i], middle(corners[i], next), centreIndex,
                                               middle(previous, corners[i])};
            result.addFace(quad, slot);
        }
    };

    std::vector<uint32_t> loop;
    std::vector<uint32_t> triangles;
    for (uint32_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> corners = mesh.faceCorners(face);
        const auto slot = static_cast<SurfaceSlot>(mesh.faces[face].slot);
        if (!split.contains(face))
        {
            // Keeps its shape; gains a point on each edge a neighbour split.
            loop.clear();
            for (std::size_t i = 0; i < corners.size(); ++i)
            {
                const uint32_t a = corners[i];
                const uint32_t b = corners[(i + 1) % corners.size()];
                loop.push_back(a);
                if (const auto found = middles.find(edgeKey(a, b)); found != middles.end())
                {
                    loop.push_back(found->second);
                }
            }
            result.addFace(loop, slot);
            continue;
        }
        triangles.clear();
        if (!isConvex(mesh, face))
        {
            triangulateFace(mesh, face, triangles);
        }
        if (triangles.empty())
        {
            splitAround(corners, slot);
            continue;
        }
        for (std::size_t i = 0; i + 2 < triangles.size(); i += 3)
        {
            const std::array<uint32_t, 3> triangle{corners[triangles[i]], corners[triangles[i + 1]],
                                                   corners[triangles[i + 2]]};
            splitAround(triangle, slot);
        }
    }
    return result;
}

PolyMesh subdivide(const PolyMesh& mesh)
{
    std::vector<uint32_t> all(mesh.faces.size());
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        all[i] = static_cast<uint32_t>(i);
    }
    return subdivideFaces(mesh, all);
}

float longestEdge(const PolyMesh& mesh)
{
    float longest = 0.0f;
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            longest =
                std::max(longest, glm::distance(mesh.positions[loop[i]], mesh.positions[loop[(i + 1) % loop.size()]]));
        }
    }
    return longest;
}

PolyMesh subdivideToEdgeLength(const PolyMesh& mesh, float maxEdgeLength, uint32_t maxFaces)
{
    PolyMesh current = mesh;
    for (int round = 0; round < kMaxRounds && longestEdge(current) > maxEdgeLength; ++round)
    {
        std::size_t nextFaces = 0;
        for (std::size_t face = 0; face < current.faces.size(); ++face)
        {
            nextFaces += piecesOf(current, face);
        }
        if (nextFaces > maxFaces)
        {
            break;
        }
        current = subdivide(current);
    }
    return current;
}

} // namespace rm::geometry