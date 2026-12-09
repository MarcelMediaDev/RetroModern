// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Primitives.cpp
//  Description: Vertex and index generation for the built-in primitive meshes.
// =====================================================================================================================

#include "Engine/Renderer/Primitives.h"

#include <glm/ext/scalar_constants.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>

namespace rm::primitives
{

namespace
{

// Appends a grid of `cells` x `cells` quads spanning [-halfSize, halfSize] along `axisU` and `axisV`, offset from
// the origin by `center`. cross(axisU, axisV) must equal `normal` so the triangles face along it.
void appendGrid(MeshData& mesh, const glm::vec3& center, const glm::vec3& normal, const glm::vec3& axisU,
                const glm::vec3& axisV, float halfSize, uint32_t cells)
{
    const auto first = static_cast<uint32_t>(mesh.vertices.size());
    const uint32_t row = cells + 1;
    for (uint32_t v = 0; v <= cells; ++v)
    {
        for (uint32_t u = 0; u <= cells; ++u)
        {
            const glm::vec2 uv{static_cast<float>(u) / static_cast<float>(cells),
                               static_cast<float>(v) / static_cast<float>(cells)};
            const glm::vec3 position =
                center + axisU * ((uv.x * 2.0f - 1.0f) * halfSize) + axisV * ((uv.y * 2.0f - 1.0f) * halfSize);
            mesh.vertices.push_back({position, normal, uv, glm::vec4(1.0f)});
        }
    }
    for (uint32_t v = 0; v < cells; ++v)
    {
        for (uint32_t u = 0; u < cells; ++u)
        {
            const uint32_t bottomLeft = first + v * row + u;
            const uint32_t bottomRight = bottomLeft + 1;
            const uint32_t topLeft = bottomLeft + row;
            const uint32_t topRight = topLeft + 1;
            mesh.indices.insert(mesh.indices.end(), {bottomLeft, bottomRight, topRight, bottomLeft, topRight, topLeft});
        }
    }
}

// Point on the unit circle in the XZ plane; angle 0 is +Z and increasing angles turn towards +X.
glm::vec3 circlePoint(uint32_t segment, uint32_t segments)
{
    const float angle = glm::two_pi<float>() * static_cast<float>(segment) / static_cast<float>(segments);
    return {std::sin(angle), 0.0f, std::cos(angle)};
}

} // namespace

MeshData cube(float size)
{
    const float half = size * 0.5f;
    MeshData mesh;
    mesh.vertices.reserve(24);
    mesh.indices.reserve(36);
    appendGrid(mesh, {half, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 1, 0}, half, 1);
    appendGrid(mesh, {-half, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, half, 1);
    appendGrid(mesh, {0, half, 0}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}, half, 1);
    appendGrid(mesh, {0, -half, 0}, {0, -1, 0}, {1, 0, 0}, {0, 0, 1}, half, 1);
    appendGrid(mesh, {0, 0, half}, {0, 0, 1}, {1, 0, 0}, {0, 1, 0}, half, 1);
    appendGrid(mesh, {0, 0, -half}, {0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, half, 1);
    return mesh;
}

MeshData plane(float size, uint32_t subdivisions)
{
    MeshData mesh;
    appendGrid(mesh, {0, 0, 0}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}, size * 0.5f, std::max(subdivisions, 1u));
    return mesh;
}

MeshData sphere(float radius, uint32_t segments, uint32_t rings)
{
    segments = std::max(segments, 3u);
    rings = std::max(rings, 2u);
    const uint32_t row = segments + 1; // The seam column is duplicated so UVs wrap cleanly.

    MeshData mesh;
    mesh.vertices.reserve(static_cast<std::size_t>(row) * (rings + 1));
    for (uint32_t ring = 0; ring <= rings; ++ring)
    {
        const float polar = glm::pi<float>() * static_cast<float>(ring) / static_cast<float>(rings);
        for (uint32_t segment = 0; segment <= segments; ++segment)
        {
            const glm::vec3 normal =
                circlePoint(segment, segments) * std::sin(polar) + glm::vec3(0.0f, std::cos(polar), 0.0f);
            const glm::vec2 uv{static_cast<float>(segment) / static_cast<float>(segments),
                               1.0f - static_cast<float>(ring) / static_cast<float>(rings)};
            mesh.vertices.push_back({normal * radius, glm::normalize(normal), uv, glm::vec4(1.0f)});
        }
    }

    for (uint32_t ring = 0; ring < rings; ++ring)
    {
        for (uint32_t segment = 0; segment < segments; ++segment)
        {
            const uint32_t upper = ring * row + segment;
            const uint32_t lower = upper + row;
            // The first and last rings meet at a pole, where one triangle of each quad has zero area.
            if (ring != 0)
            {
                mesh.indices.insert(mesh.indices.end(), {upper, lower, upper + 1});
            }
            if (ring != rings - 1)
            {
                mesh.indices.insert(mesh.indices.end(), {upper + 1, lower, lower + 1});
            }
        }
    }
    return mesh;
}

MeshData cylinder(float radius, float height, uint32_t segments)
{
    segments = std::max(segments, 3u);
    const float halfHeight = height * 0.5f;
    MeshData mesh;

    // Sides: a top and bottom vertex per segment, seam duplicated.
    for (uint32_t segment = 0; segment <= segments; ++segment)
    {
        const glm::vec3 normal = circlePoint(segment, segments);
        const float u = static_cast<float>(segment) / static_cast<float>(segments);
        mesh.vertices.push_back({normal * radius + glm::vec3(0, halfHeight, 0), normal, {u, 1.0f}, glm::vec4(1.0f)});
        mesh.vertices.push_back({normal * radius - glm::vec3(0, halfHeight, 0), normal, {u, 0.0f}, glm::vec4(1.0f)});
    }
    for (uint32_t segment = 0; segment < segments; ++segment)
    {
        const uint32_t top = segment * 2;
        const uint32_t bottom = top + 1;
        mesh.indices.insert(mesh.indices.end(), {top, bottom, bottom + 2, top, bottom + 2, top + 2});
    }

    // Caps: a centre vertex and a ring, triangulated as a fan.
    for (const float side : {1.0f, -1.0f})
    {
        const glm::vec3 normal{0.0f, side, 0.0f};
        const auto center = static_cast<uint32_t>(mesh.vertices.size());
        mesh.vertices.push_back({normal * halfHeight, normal, {0.5f, 0.5f}, glm::vec4(1.0f)});
        for (uint32_t segment = 0; segment < segments; ++segment)
        {
            const glm::vec3 point = circlePoint(segment, segments);
            const glm::vec2 uv{0.5f + 0.5f * point.x, 0.5f - 0.5f * point.z * side};
            mesh.vertices.push_back({point * radius + normal * halfHeight, normal, uv, glm::vec4(1.0f)});
        }
        for (uint32_t segment = 0; segment < segments; ++segment)
        {
            const uint32_t current = center + 1 + segment;
            const uint32_t next = center + 1 + (segment + 1) % segments;
            if (side > 0.0f)
            {
                mesh.indices.insert(mesh.indices.end(), {center, current, next});
            }
            else
            {
                mesh.indices.insert(mesh.indices.end(), {center, next, current});
            }
        }
    }
    return mesh;
}

} // namespace rm::primitives
