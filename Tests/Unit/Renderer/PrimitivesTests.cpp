// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/PrimitivesTests.cpp
//  Description: Unit tests for the primitive mesh generators: valid indices, unit normals, outward-facing
//               counter-clockwise triangles, expected sizes and vertex counts.
// =====================================================================================================================

#include "Engine/Renderer/Primitives.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <string>

namespace
{

// Checks invariants every primitive must satisfy and returns the axis-aligned bounds.
std::pair<glm::vec3, glm::vec3> validateMesh(const rm::MeshData& mesh)
{
    REQUIRE_FALSE(mesh.vertices.empty());
    REQUIRE(mesh.indices.size() % 3 == 0);

    glm::vec3 minimum(1e9f);
    glm::vec3 maximum(-1e9f);
    for (const rm::Vertex& vertex : mesh.vertices)
    {
        CHECK(glm::length(vertex.normal) == Catch::Approx(1.0f).epsilon(1e-4));
        CHECK(vertex.uv.x >= 0.0f);
        CHECK(vertex.uv.x <= 1.0f);
        CHECK(vertex.uv.y >= 0.0f);
        CHECK(vertex.uv.y <= 1.0f);
        minimum = glm::min(minimum, vertex.position);
        maximum = glm::max(maximum, vertex.position);
    }

    std::size_t badTriangles = 0;
    for (std::size_t first = 0; first < mesh.indices.size(); first += 3)
    {
        const uint32_t a = mesh.indices[first];
        const uint32_t b = mesh.indices[first + 1];
        const uint32_t c = mesh.indices[first + 2];
        REQUIRE(std::max({a, b, c}) < mesh.vertices.size());
        const glm::vec3 faceNormal = glm::cross(mesh.vertices[b].position - mesh.vertices[a].position,
                                                mesh.vertices[c].position - mesh.vertices[a].position);
        const glm::vec3 vertexNormals = mesh.vertices[a].normal + mesh.vertices[b].normal + mesh.vertices[c].normal;
        // Counter-clockwise triangles facing outward have a non-zero face normal pointing along the vertex normals.
        if (glm::length(faceNormal) < 1e-7f || glm::dot(faceNormal, vertexNormals) <= 0.0f)
        {
            ++badTriangles;
        }
    }
    CHECK(badTriangles == 0);
    return {minimum, maximum};
}

void checkBounds(const std::pair<glm::vec3, glm::vec3>& bounds, const glm::vec3& halfExtents)
{
    for (int axis = 0; axis < 3; ++axis)
    {
        INFO("axis " + std::to_string(axis));
        CHECK(bounds.first[axis] == Catch::Approx(-halfExtents[axis]).margin(1e-5));
        CHECK(bounds.second[axis] == Catch::Approx(halfExtents[axis]).margin(1e-5));
    }
}

} // namespace

TEST_CASE("Cube has 6 flat faces spanning its size", "[renderer][primitives]")
{
    const rm::MeshData mesh = rm::primitives::cube(2.0f);
    CHECK(mesh.vertices.size() == 24);
    CHECK(mesh.indices.size() == 36);
    checkBounds(validateMesh(mesh), {1.0f, 1.0f, 1.0f});
}

TEST_CASE("Plane lies in XZ, faces +Y and is subdivided", "[renderer][primitives]")
{
    const rm::MeshData mesh = rm::primitives::plane(4.0f, 3);
    CHECK(mesh.vertices.size() == 16);
    CHECK(mesh.indices.size() == 3 * 3 * 6);
    checkBounds(validateMesh(mesh), {2.0f, 0.0f, 2.0f});
    CHECK(std::ranges::all_of(mesh.vertices, [](const rm::Vertex& vertex) { return vertex.normal.y == 1.0f; }));
    CHECK(rm::primitives::plane(1.0f, 0).indices.size() == 6);
}

TEST_CASE("Sphere is closed with outward normals and no degenerate pole triangles", "[renderer][primitives]")
{
    const rm::MeshData mesh = rm::primitives::sphere(1.5f, 8, 6);
    CHECK(mesh.vertices.size() == 9 * 7);
    // Two triangles per quad, minus one per segment at each pole.
    CHECK(mesh.indices.size() == (8 * 6 * 2 - 2 * 8) * 3);
    checkBounds(validateMesh(mesh), {1.5f, 1.5f, 1.5f});
    for (const rm::Vertex& vertex : mesh.vertices)
    {
        CHECK(glm::length(vertex.position) == Catch::Approx(1.5f));
    }
}

TEST_CASE("Cylinder has smooth sides and flat caps", "[renderer][primitives]")
{
    const rm::MeshData mesh = rm::primitives::cylinder(0.5f, 2.0f, 4);
    CHECK(mesh.vertices.size() == 5 * 2 + 2 * (1 + 4));
    CHECK(mesh.indices.size() == (4 * 2 + 2 * 4) * 3);
    // With 4 segments the corners lie on the X and Z axes, so the bounds are exact.
    checkBounds(validateMesh(mesh), {0.5f, 1.0f, 0.5f});
}

TEST_CASE("Primitive segment counts are clamped to usable minimums", "[renderer][primitives]")
{
    validateMesh(rm::primitives::sphere(1.0f, 0, 0));
    validateMesh(rm::primitives::cylinder(1.0f, 1.0f, 1));
    CHECK(rm::primitives::sphere(1.0f, 0, 0).vertices.size() == 4 * 3);
}
