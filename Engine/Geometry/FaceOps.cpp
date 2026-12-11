// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/FaceOps.cpp
//  Description: Implementation of the whole-face operations.
// =====================================================================================================================
#include "Engine/Geometry/FaceOps.h"

#include "Engine/Geometry/Triangulate.h"

#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <unordered_map>
#include <unordered_set>

namespace rm::geometry
{

namespace
{

uint64_t directedKey(uint32_t from, uint32_t to)
{
    return (static_cast<uint64_t>(from) << 32U) | to;
}

uint64_t undirectedKey(uint32_t a, uint32_t b)
{
    return directedKey(std::min(a, b), std::max(a, b));
}

// Distance along the ray to the triangle (either side), or a negative number.
double intersect(const glm::dvec3& origin, const glm::dvec3& direction, const glm::dvec3& a, const glm::dvec3& b,
                 const glm::dvec3& c)
{
    constexpr double kEpsilon = 1.0e-12;
    const glm::dvec3 edge1 = b - a;
    const glm::dvec3 edge2 = c - a;
    const glm::dvec3 p = glm::cross(direction, edge2);
    const double determinant = glm::dot(edge1, p);
    if (std::abs(determinant) < kEpsilon)
    {
        return -1.0;
    }
    const double inverse = 1.0 / determinant;
    const glm::dvec3 offset = origin - a;
    const double u = glm::dot(offset, p) * inverse;
    if (u < 0.0 || u > 1.0)
    {
        return -1.0;
    }
    const glm::dvec3 q = glm::cross(offset, edge1);
    const double v = glm::dot(direction, q) * inverse;
    if (v < 0.0 || u + v > 1.0)
    {
        return -1.0;
    }
    return glm::dot(edge2, q) * inverse;
}

} // namespace

std::optional<FaceHit> raycastFaces(const PolyMesh& mesh, const glm::vec3& origin, const glm::vec3& direction)
{
    std::optional<FaceHit> best;
    std::vector<uint32_t> triangles;
    for (uint32_t face = 0; face < mesh.faces.size(); ++face)
    {
        triangles.clear();
        triangulateFace(mesh, face, triangles);
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i + 2 < triangles.size(); i += 3)
        {
            const double t = intersect(origin, direction, mesh.positions[loop[triangles[i]]],
                                       mesh.positions[loop[triangles[i + 1]]], mesh.positions[loop[triangles[i + 2]]]);
            if (t > 0.0 && (!best || static_cast<float>(t) < best->distance))
            {
                best = FaceHit{.face = face, .distance = static_cast<float>(t)};
            }
        }
    }
    return best;
}

std::vector<uint32_t> flatRegion(const PolyMesh& mesh, uint32_t seed, float maxAngleDegrees)
{
    std::vector<uint32_t> region;
    if (seed >= mesh.faces.size())
    {
        return region;
    }
    std::unordered_map<uint64_t, std::vector<uint32_t>> edgeFaces;
    for (uint32_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            edgeFaces[undirectedKey(loop[i], loop[(i + 1) % loop.size()])].push_back(face);
        }
    }
    const glm::vec3 seedNormal = glm::normalize(faceAreaNormal(mesh, seed));
    const float limit = std::cos(glm::radians(maxAngleDegrees));
    std::unordered_set<uint32_t> seen{seed};
    region.push_back(seed);
    for (std::size_t next = 0; next < region.size(); ++next)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(region[next]);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            for (const uint32_t other : edgeFaces[undirectedKey(loop[i], loop[(i + 1) % loop.size()])])
            {
                if (seen.contains(other))
                {
                    continue;
                }
                const glm::vec3 area = faceAreaNormal(mesh, other);
                if (glm::length(area) > 0.0f && glm::dot(glm::normalize(area), seedNormal) >= limit)
                {
                    seen.insert(other);
                    region.push_back(other);
                }
            }
        }
    }
    return region;
}

glm::vec3 regionNormal(const PolyMesh& mesh, const std::vector<uint32_t>& faces)
{
    glm::vec3 sum{0.0f};
    for (const uint32_t face : faces)
    {
        sum += faceAreaNormal(mesh, face);
    }
    const float length = glm::length(sum);
    return length > 1.0e-9f ? sum / length : glm::vec3(0.0f);
}

glm::vec3 regionCentre(const PolyMesh& mesh, const std::vector<uint32_t>& faces)
{
    glm::dvec3 sum{0.0};
    std::size_t count = 0;
    for (const uint32_t face : faces)
    {
        for (const uint32_t vertex : mesh.faceCorners(face))
        {
            sum += glm::dvec3(mesh.positions[vertex]);
            ++count;
        }
    }
    return count > 0 ? glm::vec3(sum / static_cast<double>(count)) : glm::vec3(0.0f);
}

std::vector<std::pair<uint32_t, uint32_t>> regionOutline(const PolyMesh& mesh, const std::vector<uint32_t>& faces)
{
    std::unordered_set<uint64_t> directed;
    for (const uint32_t face : faces)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            directed.insert(directedKey(loop[i], loop[(i + 1) % loop.size()]));
        }
    }
    std::vector<std::pair<uint32_t, uint32_t>> outline;
    for (const uint32_t face : faces)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            const uint32_t from = loop[i];
            const uint32_t to = loop[(i + 1) % loop.size()];
            if (!directed.contains(directedKey(to, from)))
            {
                outline.emplace_back(from, to);
            }
        }
    }
    return outline;
}

PolyMesh pushPullFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces, const glm::vec3& normal,
                       float distance)
{
    PolyMesh result = mesh;
    std::unordered_set<uint32_t> moved;
    for (const uint32_t face : faces)
    {
        for (const uint32_t vertex : mesh.faceCorners(face))
        {
            if (moved.insert(vertex).second)
            {
                result.positions[vertex] += normal * distance;
            }
        }
    }
    return result;
}

PolyMesh extrudeFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces, const glm::vec3& normal,
                      float distance)
{
    PolyMesh result = mesh;
    std::unordered_map<uint32_t, uint32_t> copies;
    for (const uint32_t face : faces)
    {
        for (const uint32_t vertex : mesh.faceCorners(face))
        {
            if (!copies.contains(vertex))
            {
                copies.emplace(vertex, result.addVertex(mesh.positions[vertex] + normal * distance));
            }
        }
    }
    for (const uint32_t face : faces)
    {
        const PolyFace& info = mesh.faces[face];
        for (uint32_t i = 0; i < info.count; ++i)
        {
            result.corners[info.first + i] = copies.at(mesh.corners[info.first + i]);
        }
    }
    for (const auto& [from, to] : regionOutline(mesh, faces))
    {
        const std::array<uint32_t, 4> quad{from, to, copies.at(to), copies.at(from)};
        result.addFace(quad, SurfaceSlot::Sides);
    }
    return result;
}

} // namespace rm::geometry