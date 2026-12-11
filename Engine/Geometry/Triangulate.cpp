// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Triangulate.cpp
//  Description: Ear-clipping triangulation of polygon faces, smoothed or flat normals and metre-scaled texture
//               coordinates.
// =====================================================================================================================

#include "Engine/Geometry/Triangulate.h"

#include "Engine/Core/Assert.h"

#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rm::geometry
{

namespace
{

// Faces and ears with a smaller doubled area (square metres) are treated as having none.
constexpr double kAreaEpsilon = 1.0e-10;

// The face's corners projected onto the plane it is most parallel to, mirrored where needed so the loop is
// counter-clockwise in 2D (given that its normal points the way the loop winds).
std::vector<glm::dvec2> project(const PolyMesh& mesh, std::span<const uint32_t> loop, const glm::vec3& normal)
{
    const glm::vec3 absolute = glm::abs(normal);
    std::vector<glm::dvec2> points;
    points.reserve(loop.size());
    for (const uint32_t vertex : loop)
    {
        const glm::vec3& p = mesh.positions[vertex];
        if (absolute.x >= absolute.y && absolute.x >= absolute.z)
        {
            points.emplace_back(normal.x > 0.0f ? p.y : -p.y, p.z);
        }
        else if (absolute.y >= absolute.z)
        {
            points.emplace_back(normal.y > 0.0f ? p.z : -p.z, p.x);
        }
        else
        {
            points.emplace_back(normal.z > 0.0f ? p.x : -p.x, p.y);
        }
    }
    return points;
}

double cross2(const glm::dvec2& a, const glm::dvec2& b, const glm::dvec2& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

// Whether `p` is inside the counter-clockwise triangle or on its border, other than at its corners. A point on the
// border blocks the ear: the new edge would pass through it and leave the polygon pinched.
bool blocksEar(const glm::dvec2& p, const glm::dvec2& a, const glm::dvec2& b, const glm::dvec2& c)
{
    if (p == a || p == b || p == c)
    {
        return false;
    }
    return cross2(a, b, p) >= -kAreaEpsilon && cross2(b, c, p) >= -kAreaEpsilon && cross2(c, a, p) >= -kAreaEpsilon;
}

// Ear clipping. Appends triangles as indices into the face's loop. Corners on a straight line between their
// neighbours are kept as ear tips of neighbouring ears, so no triangle edge ends in the middle of another.
void triangulateLoop(const std::vector<glm::dvec2>& points, std::vector<uint32_t>& triangles)
{
    std::vector<uint32_t> remaining(points.size());
    for (uint32_t i = 0; i < remaining.size(); ++i)
    {
        remaining[i] = i;
    }

    while (remaining.size() > 3)
    {
        bool clipped = false;
        const std::size_t n = remaining.size();
        for (std::size_t i = 0; i < n && !clipped; ++i)
        {
            const uint32_t previous = remaining[(i + n - 1) % n];
            const uint32_t current = remaining[i];
            const uint32_t next = remaining[(i + 1) % n];
            if (cross2(points[previous], points[current], points[next]) <= kAreaEpsilon)
            {
                continue;
            }
            const bool blocked = std::ranges::any_of(remaining,
                                                     [&](uint32_t other)
                                                     {
                                                         return other != previous && other != current &&
                                                                other != next &&
                                                                blocksEar(points[other], points[previous],
                                                                          points[current], points[next]);
                                                     });
            if (blocked)
            {
                continue;
            }
            triangles.insert(triangles.end(), {previous, current, next});
            remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(i));
            clipped = true;
        }
        if (!clipped)
        {
            // No ear (a self-touching or numerically awkward loop): fan out what is left, skipping flat triangles.
            for (std::size_t i = 1; i + 1 < remaining.size(); ++i)
            {
                if (std::abs(cross2(points[remaining[0]], points[remaining[i]], points[remaining[i + 1]])) >
                    kAreaEpsilon)
                {
                    triangles.insert(triangles.end(), {remaining[0], remaining[i], remaining[i + 1]});
                }
            }
            return;
        }
    }
    if (std::abs(cross2(points[remaining[0]], points[remaining[1]], points[remaining[2]])) > kAreaEpsilon)
    {
        triangles.insert(triangles.end(), {remaining[0], remaining[1], remaining[2]});
    }
}

// Texture coordinates in metres on the plane most parallel to the face, oriented so a texture is not mirrored when
// seen from outside.
glm::vec2 textureCoordinate(const glm::vec3& p, const glm::vec3& normal)
{
    const glm::vec3 absolute = glm::abs(normal);
    if (absolute.y >= absolute.x && absolute.y >= absolute.z)
    {
        return normal.y >= 0.0f ? glm::vec2(p.x, -p.z) : glm::vec2(p.x, p.z);
    }
    if (absolute.x >= absolute.z)
    {
        return normal.x >= 0.0f ? glm::vec2(-p.z, p.y) : glm::vec2(p.z, p.y);
    }
    return normal.z >= 0.0f ? glm::vec2(p.x, p.y) : glm::vec2(-p.x, p.y);
}

// For each vertex, the faces that use it (compressed rows).
struct VertexFaces
{
    std::vector<uint32_t> start;
    std::vector<uint32_t> faces;

    [[nodiscard]] std::span<const uint32_t> of(uint32_t vertex) const
    {
        return std::span<const uint32_t>(faces).subspan(start[vertex], start[vertex + 1] - start[vertex]);
    }
};

VertexFaces buildVertexFaces(const PolyMesh& mesh)
{
    VertexFaces result;
    result.start.assign(mesh.positions.size() + 1, 0);
    for (const uint32_t corner : mesh.corners)
    {
        ++result.start[corner + 1];
    }
    for (std::size_t i = 1; i < result.start.size(); ++i)
    {
        result.start[i] += result.start[i - 1];
    }
    result.faces.resize(mesh.corners.size());
    std::vector<uint32_t> fill(result.start.begin(), result.start.end() - 1);
    for (uint32_t face = 0; face < mesh.faces.size(); ++face)
    {
        for (const uint32_t corner : mesh.faceCorners(face))
        {
            result.faces[fill[corner]++] = face;
        }
    }
    return result;
}

} // namespace

void triangulateFace(const PolyMesh& mesh, std::size_t face, std::vector<uint32_t>& cornerIndices)
{
    const glm::vec3 area = faceAreaNormal(mesh, face);
    const float length = glm::length(area);
    if (length <= 0.0f)
    {
        return;
    }
    const std::span<const uint32_t> loop = mesh.faceCorners(face);
    if (loop.size() == 3)
    {
        cornerIndices.insert(cornerIndices.end(), {0, 1, 2});
        return;
    }
    triangulateLoop(project(mesh, loop, area / length), cornerIndices);
}

std::vector<SurfaceMesh> triangulate(const PolyMesh& mesh, const TriangulateOptions& options)
{
    RM_ASSERT(options.metresPerTextureRepeat > 0.0f, "Texture repeat size must be positive");
    const float uvScale = 1.0f / options.metresPerTextureRepeat;

    std::vector<glm::vec3> normals(mesh.faces.size()); // unit, zero for degenerate faces
    std::vector<glm::vec3> areaNormals(mesh.faces.size());
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        areaNormals[face] = faceAreaNormal(mesh, face);
        const float length = glm::length(areaNormals[face]);
        normals[face] = length > 0.0f ? areaNormals[face] / length : glm::vec3(0.0f);
    }

    const bool smooth = mesh.smoothAngleDegrees > 0.0f;
    const float smoothCosine = std::cos(glm::radians(mesh.smoothAngleDegrees));
    VertexFaces vertexFaces;
    if (smooth)
    {
        vertexFaces = buildVertexFaces(mesh);
    }

    std::array<TriangleMesh, kSurfaceSlotCount> perSlot;
    std::array<bool, kSurfaceSlotCount> used{};

    std::vector<uint32_t> localTriangles;
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        if (normals[face] == glm::vec3(0.0f))
        {
            continue;
        }
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        localTriangles.clear();
        if (loop.size() == 3)
        {
            localTriangles = {0, 1, 2};
        }
        else
        {
            triangulateLoop(project(mesh, loop, normals[face]), localTriangles);
        }
        if (localTriangles.empty())
        {
            continue;
        }

        const uint8_t slot = std::min<uint8_t>(mesh.faces[face].slot, kSurfaceSlotCount - 1);
        used[slot] = true;
        TriangleMesh& out = perSlot[slot];
        const auto first = static_cast<uint32_t>(out.positions.size());
        for (const uint32_t vertex : loop)
        {
            const glm::vec3& position = mesh.positions[vertex];
            glm::vec3 normal = normals[face];
            if (smooth)
            {
                glm::vec3 sum{0.0f};
                for (const uint32_t other : vertexFaces.of(vertex))
                {
                    if (glm::dot(normals[other], normals[face]) >= smoothCosine)
                    {
                        sum += areaNormals[other];
                    }
                }
                if (glm::length(sum) > 0.0f)
                {
                    normal = glm::normalize(sum);
                }
            }
            out.positions.push_back(position);
            out.normals.push_back(normal);
            out.uvs.push_back(textureCoordinate(position, normals[face]) * uvScale);
        }
        for (const uint32_t local : localTriangles)
        {
            out.indices.push_back(first + local);
        }
    }

    std::vector<SurfaceMesh> result;
    for (uint8_t slot = 0; slot < kSurfaceSlotCount; ++slot)
    {
        if (used[slot])
        {
            result.push_back({.slot = slot, .mesh = std::move(perSlot[slot])});
        }
    }
    return result;
}

} // namespace rm::geometry
