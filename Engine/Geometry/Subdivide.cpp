// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Subdivide.cpp
//  Description: Implementation of face subdivision.
// =====================================================================================================================
#include "Engine/Geometry/Subdivide.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <unordered_map>
#include <span>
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

    std::vector<uint32_t> loop;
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
            longest = std::max(longest, glm::distance(mesh.positions[loop[i]], mesh.positions[loop[(i + 1) % loop.size()]]));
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
        for (const PolyFace& face : current.faces)
        {
            nextFaces += face.count;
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