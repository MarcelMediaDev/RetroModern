// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Geometry/GeometryTests.cpp
//  Description: Unit tests of the geometry module: polygon mesh measurements, validation, triangulation (concave
//               faces, straight-line corners, smoothing, metre-scaled texture coordinates), the shape generators and
//               the path sweeps.
// =====================================================================================================================

#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/Subdivide.h"
#include "Engine/Geometry/Sweep.h"
#include "Engine/Geometry/Triangulate.h"
#include "Engine/Geometry/Validate.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <array>
#include <cmath>
#include <limits>

using Catch::Approx;
using namespace rm::geometry;

namespace
{

// Sum of the areas of all triangles of every slot.
double triangleArea(const std::vector<SurfaceMesh>& surfaces)
{
    double area = 0.0;
    for (const SurfaceMesh& surface : surfaces)
    {
        const TriangleMesh& mesh = surface.mesh;
        for (std::size_t i = 0; i < mesh.indices.size(); i += 3)
        {
            const glm::vec3& a = mesh.positions[mesh.indices[i]];
            const glm::vec3& b = mesh.positions[mesh.indices[i + 1]];
            const glm::vec3& c = mesh.positions[mesh.indices[i + 2]];
            area += 0.5 * glm::length(glm::cross(b - a, c - a));
        }
    }
    return area;
}

std::size_t triangleCount(const std::vector<SurfaceMesh>& surfaces)
{
    std::size_t count = 0;
    for (const SurfaceMesh& surface : surfaces)
    {
        count += surface.mesh.triangleCount();
    }
    return count;
}

PolyMesh unitQuad()
{
    PolyMesh mesh;
    const std::array<uint32_t, 4> loop{mesh.addVertex({0, 0, 0}), mesh.addVertex({1, 0, 0}), mesh.addVertex({1, 1, 0}),
                                       mesh.addVertex({0, 1, 0})};
    mesh.addFace(loop, SurfaceSlot::Top);
    return mesh;
}

} // namespace

TEST_CASE("Face normals, bounds and measurements of a mesh", "[geometry]")
{
    const PolyMesh quad = unitQuad();
    CHECK(faceAreaNormal(quad, 0).z == Approx(2.0f)); // twice the area of the unit square

    const PolyMesh box = generateShape({.kind = ShapeKind::Box, .size = {2.0f, 3.0f, 4.0f}});
    CHECK(isClosed(box));
    CHECK(signedVolume(box) == Approx(24.0));
    const Bounds bounds = boundsOf(box);
    CHECK(bounds.min == glm::vec3(-1.0f, 0.0f, -2.0f));
    CHECK(bounds.max == glm::vec3(1.0f, 3.0f, 2.0f));
    CHECK_FALSE(isClosed(quad));
    CHECK(boundsOf(PolyMesh{}).size() == glm::vec3(0.0f));
}

TEST_CASE("Validation accepts good meshes and explains bad ones", "[geometry]")
{
    CHECK(validate(generateShape({})));

    SECTION("empty")
    {
        const auto result = validate(PolyMesh{});
        REQUIRE_FALSE(result);
        CHECK(result.error().message.find("no faces") != std::string::npos);
    }
    SECTION("a position that is not finite")
    {
        PolyMesh mesh = unitQuad();
        mesh.positions[2].x = std::numeric_limits<float>::quiet_NaN();
        CHECK_FALSE(validate(mesh));
    }
    SECTION("an index that does not exist")
    {
        PolyMesh mesh = unitQuad();
        mesh.corners[1] = 99;
        CHECK_FALSE(validate(mesh));
    }
    SECTION("a face with no area")
    {
        PolyMesh mesh;
        const std::array<uint32_t, 3> loop{mesh.addVertex({0, 0, 0}), mesh.addVertex({1, 0, 0}),
                                           mesh.addVertex({2, 0, 0})};
        mesh.addFace(loop, SurfaceSlot::Top);
        CHECK_FALSE(validate(mesh));
    }
    SECTION("a face using a point twice")
    {
        PolyMesh mesh = unitQuad();
        mesh.corners[3] = mesh.corners[0];
        CHECK_FALSE(validate(mesh));
    }
    SECTION("a surface that does not exist")
    {
        PolyMesh mesh = unitQuad();
        mesh.faces[0].slot = 9;
        CHECK_FALSE(validate(mesh));
    }
    SECTION("more detail than the budget")
    {
        const PolyMesh box = generateShape({});
        const auto result = validate(box, {.maxFaces = 3, .maxVertices = 1000});
        REQUIRE_FALSE(result);
        CHECK(result.error().message.find("too much detail") != std::string::npos);
    }
}

TEST_CASE("Triangulation keeps the area of convex, concave and straight-edged faces", "[geometry]")
{
    SECTION("a quad gives two triangles")
    {
        const auto surfaces = triangulate(unitQuad());
        REQUIRE(surfaces.size() == 1);
        CHECK(surfaces[0].slot == static_cast<uint8_t>(SurfaceSlot::Top));
        CHECK(surfaces[0].mesh.triangleCount() == 2);
        CHECK(triangleArea(surfaces) == Approx(1.0));
    }
    SECTION("an L-shaped face")
    {
        PolyMesh mesh;
        const std::array<glm::vec3, 6> points{{{0, 0, 0}, {2, 0, 0}, {2, 1, 0}, {1, 1, 0}, {1, 2, 0}, {0, 2, 0}}};
        std::array<uint32_t, 6> loop{};
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            loop[i] = mesh.addVertex(points[i]);
        }
        mesh.addFace(loop, SurfaceSlot::Top);
        const auto surfaces = triangulate(mesh);
        CHECK(triangleCount(surfaces) == 4);
        CHECK(triangleArea(surfaces) == Approx(3.0));
        for (const glm::vec3& normal : surfaces[0].mesh.normals)
        {
            CHECK(normal.z == Approx(1.0f));
        }
    }
    SECTION("a corner on a straight edge is still used")
    {
        PolyMesh mesh;
        const std::array<uint32_t, 5> loop{mesh.addVertex({0, 0, 0}), mesh.addVertex({0.5f, 0, 0}),
                                           mesh.addVertex({1, 0, 0}), mesh.addVertex({1, 1, 0}),
                                           mesh.addVertex({0, 1, 0})};
        mesh.addFace(loop, SurfaceSlot::Top);
        const auto surfaces = triangulate(mesh);
        CHECK(triangleCount(surfaces) == 3);
        CHECK(triangleArea(surfaces) == Approx(1.0));
        // Every triangle corner list uses the middle point (no T-junction).
        bool used = false;
        const TriangleMesh& triangles = surfaces[0].mesh;
        for (const uint32_t index : triangles.indices)
        {
            used = used || triangles.positions[index] == glm::vec3(0.5f, 0, 0);
        }
        CHECK(used);
    }
    SECTION("a face with no area produces nothing")
    {
        PolyMesh mesh;
        const std::array<uint32_t, 3> loop{mesh.addVertex({0, 0, 0}), mesh.addVertex({1, 0, 0}),
                                           mesh.addVertex({2, 0, 0})};
        mesh.addFace(loop, SurfaceSlot::Top);
        CHECK(triangulate(mesh).empty());
    }
}

TEST_CASE("Triangle winding follows the face normal on every face of a box", "[geometry]")
{
    const PolyMesh box = generateShape({.kind = ShapeKind::Box, .size = {2.0f, 1.0f, 3.0f}});
    const glm::vec3 center = boundsOf(box).center();
    for (const SurfaceMesh& surface : triangulate(box))
    {
        const TriangleMesh& mesh = surface.mesh;
        for (std::size_t i = 0; i < mesh.indices.size(); i += 3)
        {
            const glm::vec3& a = mesh.positions[mesh.indices[i]];
            const glm::vec3& b = mesh.positions[mesh.indices[i + 1]];
            const glm::vec3& c = mesh.positions[mesh.indices[i + 2]];
            const glm::vec3 geometric = glm::normalize(glm::cross(b - a, c - a));
            CHECK(glm::dot(geometric, mesh.normals[mesh.indices[i]]) == Approx(1.0f));
            CHECK(glm::dot(geometric, (a + b + c) / 3.0f - center) > 0.0f);
        }
    }
}

TEST_CASE("Faces are grouped by surface slot in slot order", "[geometry]")
{
    const auto surfaces = triangulate(generateShape({.kind = ShapeKind::Box, .size = {1.0f, 1.0f, 1.0f}}));
    REQUIRE(surfaces.size() == 3);
    CHECK(surfaces[0].slot == static_cast<uint8_t>(SurfaceSlot::Top));
    CHECK(surfaces[1].slot == static_cast<uint8_t>(SurfaceSlot::Sides));
    CHECK(surfaces[2].slot == static_cast<uint8_t>(SurfaceSlot::Bottom));
    CHECK(surfaces[0].mesh.triangleCount() == 2);
    CHECK(surfaces[1].mesh.triangleCount() == 8);
    CHECK(surfaces[2].mesh.triangleCount() == 2);
}

TEST_CASE("Texture coordinates are measured in metres", "[geometry]")
{
    const PolyMesh box = generateShape({.kind = ShapeKind::Box, .size = {2.0f, 1.0f, 4.0f}});

    SECTION("one repeat per metre")
    {
        const auto surfaces = triangulate(box, {.metresPerTextureRepeat = 1.0f});
        const TriangleMesh& top = surfaces[0].mesh;
        glm::vec2 minimum(1e9f);
        glm::vec2 maximum(-1e9f);
        for (const glm::vec2& uv : top.uvs)
        {
            minimum = glm::min(minimum, uv);
            maximum = glm::max(maximum, uv);
        }
        CHECK(maximum.x - minimum.x == Approx(2.0f));
        CHECK(maximum.y - minimum.y == Approx(4.0f));
    }
    SECTION("larger repeats stretch the texture")
    {
        const auto surfaces = triangulate(box, {.metresPerTextureRepeat = 2.0f});
        const TriangleMesh& top = surfaces[0].mesh;
        glm::vec2 minimum(1e9f);
        glm::vec2 maximum(-1e9f);
        for (const glm::vec2& uv : top.uvs)
        {
            minimum = glm::min(minimum, uv);
            maximum = glm::max(maximum, uv);
        }
        CHECK(maximum.x - minimum.x == Approx(1.0f));
        CHECK(maximum.y - minimum.y == Approx(2.0f));
    }
}

TEST_CASE("Smoothing averages normals only below the smoothing angle", "[geometry]")
{
    PolyMesh box = generateShape({.kind = ShapeKind::Box, .size = {1.0f, 1.0f, 1.0f}});

    SECTION("flat")
    {
        for (const SurfaceMesh& surface : triangulate(box))
        {
            for (const glm::vec3& normal : surface.mesh.normals)
            {
                CHECK(std::abs(glm::dot(glm::abs(normal), glm::vec3(1.0f))) == Approx(1.0f));
            }
        }
    }
    SECTION("below the angle between faces stays flat")
    {
        box.smoothAngleDegrees = 45.0f;
        for (const SurfaceMesh& surface : triangulate(box))
        {
            for (const glm::vec3& normal : surface.mesh.normals)
            {
                CHECK(std::abs(glm::dot(glm::abs(normal), glm::vec3(1.0f))) == Approx(1.0f));
            }
        }
    }
    SECTION("above the angle between faces blends them")
    {
        box.smoothAngleDegrees = 100.0f;
        for (const SurfaceMesh& surface : triangulate(box))
        {
            for (const glm::vec3& normal : surface.mesh.normals)
            {
                CHECK(glm::length(normal) == Approx(1.0f));
                CHECK(std::abs(normal.x) == Approx(0.57735f).margin(0.001f));
                CHECK(std::abs(normal.y) == Approx(0.57735f).margin(0.001f));
                CHECK(std::abs(normal.z) == Approx(0.57735f).margin(0.001f));
            }
        }
    }
}

TEST_CASE("Extruding an outline makes a closed solid of the right volume", "[geometry]")
{
    const std::array<glm::vec2, 3> triangle{{{0.0f, 0.0f}, {2.0f, 0.0f}, {0.0f, 3.0f}}};
    const std::array<SurfaceSlot, 3> edges{SurfaceSlot::Bottom, SurfaceSlot::Sides, SurfaceSlot::Top};
    PolyMesh mesh;
    appendExtrusion(mesh, triangle, {.origin = {0, 0, 0}, .u = {1, 0, 0}, .v = {0, 1, 0}}, 4.0f, SurfaceSlot::Sides,
                    edges);
    CHECK(mesh.faceCount() == 5);
    CHECK(isClosed(mesh));
    CHECK(signedVolume(mesh) == Approx(12.0));
    CHECK(validate(mesh));
}

TEST_CASE("A curved ramp fills its box at every angle", "[geometry][shapes]")
{
    for (const float angle : {10.0f, 45.0f, 100.0f, 180.0f, 270.0f})
    {
        for (const float lane : {0.05f, 2.0f, 50.0f})
        {
            INFO(angle << " degrees, lane " << lane);
            const PolyMesh mesh = generateShape(
                {.kind = ShapeKind::CurvedRamp, .size = {3.0f, 1.0f, 5.0f}, .angleDegrees = angle, .laneWidth = lane});
            REQUIRE(validate(mesh));
            CHECK(isClosed(mesh));
            CHECK(signedVolume(mesh) > 0.0);
            const Bounds bounds = boundsOf(mesh);
            CHECK(bounds.size().x == Approx(3.0f));
            CHECK(bounds.size().z == Approx(5.0f));
            CHECK((bounds.min.x + bounds.max.x) == Approx(0.0f).margin(1e-5f));
            CHECK((bounds.min.z + bounds.max.z) == Approx(0.0f).margin(1e-5f));
        }
    }
}

TEST_CASE("Every shape is valid, closed, outward facing and sits on its origin", "[geometry][shapes]")
{
    const std::array<float, 3> samples{0.05f, 1.0f, 37.5f};
    for (const ShapeInfo& info : shapeKinds())
    {
        for (const float width : samples)
        {
            for (const float height : samples)
            {
                for (const float length : samples)
                {
                    const ShapeParams params{.kind = info.kind, .size = {width, height, length}};
                    INFO(info.name << " " << width << " x " << height << " x " << length);
                    const PolyMesh mesh = generateShape(params);
                    REQUIRE(validate(mesh));
                    CHECK(isClosed(mesh));
                    CHECK(signedVolume(mesh) > 0.0);
                    const Bounds bounds = boundsOf(mesh);
                    CHECK(bounds.min.y == Approx(0.0f).margin(1e-6f));
                    CHECK(bounds.size().x == Approx(width));
                    CHECK(bounds.size().y == Approx(height));
                    CHECK(bounds.size().z == Approx(length));
                    CHECK((bounds.min.x + bounds.max.x) == Approx(0.0f).margin(1e-5f));
                    CHECK((bounds.min.z + bounds.max.z) == Approx(0.0f).margin(1e-5f));

                    const auto surfaces = triangulate(mesh);
                    CHECK(triangleCount(surfaces) >= 4);
                }
            }
        }
    }
}

TEST_CASE("Subdividing keeps the openings of walls and arches open", "[geometry][subdivide]")
{
    for (const ShapeKind kind : {ShapeKind::Wall, ShapeKind::Arch})
    {
        ShapeParams params = shapeInfo(kind).defaults;
        if (kind == ShapeKind::Wall)
        {
            params.opening = OpeningKind::Door;
        }
        INFO(shapeInfo(kind).name);
        const PolyMesh shape = generateShape(params);
        const PolyMesh divided = subdivide(shape);
        REQUIRE(validate(divided));
        CHECK(isClosed(divided));
        CHECK(triangleArea(triangulate(divided)) == Approx(triangleArea(triangulate(shape))));
        CHECK(signedVolume(divided) == Approx(signedVolume(shape)));
    }
}

TEST_CASE("Every path profile builds a valid mesh, and a road lies above its points", "[geometry][path]")
{
    const std::array<glm::vec3, 3> points{{{0.0f, 0.0f, 0.0f}, {6.0f, 0.0f, -4.0f}, {12.0f, 0.0f, 0.0f}}};
    for (const PathProfileInfo& info : pathProfiles())
    {
        INFO(info.name);
        const PolyMesh mesh = buildPath(info.defaults, points, {});
        REQUIRE_FALSE(mesh.faces.empty());
        CHECK(validate(mesh));
        if (info.profile == PathProfile::Road)
        {
            // Laid on a surface at the points' height, its own surface must not lie in that surface's plane.
            CHECK(boundsOf(mesh).max.y > 0.0f);
            CHECK(boundsOf(mesh).min.y < 0.0f);
        }
    }
}

TEST_CASE("Box and ramp volumes and the ramp's slope", "[geometry][shapes]")
{
    const glm::vec3 size{2.0f, 1.5f, 6.0f};
    CHECK(signedVolume(generateShape({.kind = ShapeKind::Box, .size = size})) == Approx(18.0));

    const PolyMesh ramp = generateShape({.kind = ShapeKind::Ramp, .size = size});
    CHECK(signedVolume(ramp) == Approx(9.0));
    // The tall end is at the front (-Z): the highest points have z at the minimum.
    for (const glm::vec3& p : ramp.positions)
    {
        if (p.y > 1.0f)
        {
            CHECK(p.z == Approx(-3.0f));
        }
    }
    // The sloping face is the only one in the Top slot, and it faces up and towards the low end.
    for (std::size_t face = 0; face < ramp.faceCount(); ++face)
    {
        if (ramp.faces[face].slot == static_cast<uint8_t>(SurfaceSlot::Top))
        {
            const glm::vec3 normal = glm::normalize(faceAreaNormal(ramp, face));
            CHECK(normal.y > 0.0f);
            CHECK(normal.z > 0.0f);
        }
    }

    // The slope shown to users is height over length, and setting it keeps the length.
    CHECK(slopeDegrees(size) == Approx(14.04).margin(0.01));
    CHECK(heightForSlope(6.0f, 45.0f) == Approx(6.0f));
    CHECK(heightForSlope(6.0f, 89.9f) == Approx(kMaxShapeSize));
}

TEST_CASE("Sizes outside the limits are clamped", "[geometry][shapes]")
{
    const PolyMesh tiny = generateShape({.kind = ShapeKind::Box, .size = {0.0f, -3.0f, 0.001f}});
    CHECK(validate(tiny));
    CHECK(boundsOf(tiny).size().x == Approx(kMinShapeSize));
    const PolyMesh huge = generateShape({.kind = ShapeKind::Box, .size = {1e6f, 1.0f, 1.0f}});
    CHECK(boundsOf(huge).size().x == Approx(kMaxShapeSize));
}

TEST_CASE("The shape table lists every kind once with names for the surfaces it uses", "[geometry][shapes]")
{
    CHECK(shapeKinds().size() == 13);
    for (const ShapeInfo& info : shapeKinds())
    {
        CHECK(&shapeInfo(info.kind) == &info);
        CHECK(std::string(info.name).size() > 0);
        CHECK(info.slotNames[0] != nullptr);
        const PolyMesh mesh = generateShape({.kind = info.kind, .size = info.defaults.size});
        for (const PolyFace& face : mesh.faces)
        {
            CHECK(info.slotNames[face.slot] != nullptr);
        }
    }
}

TEST_CASE("Rays hit the terrain from straight above and at an angle", "[geometry][terrain]")
{
    Heightfield field = makeFlatHeightfield(8, 1.0f, 2.0f);
    field.height(4, 4) = 3.0f;

    const std::optional<float> down = raycastHeightfield(field, {0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f});
    REQUIRE(down.has_value());
    CHECK(*down == Approx(7.0f).margin(0.01f));

    const std::optional<float> slanted = raycastHeightfield(field, {-3.0f, 6.0f, 2.0f}, {1.0f, -1.0f, 0.0f});
    REQUIRE(slanted.has_value());
    CHECK(*slanted == Approx(4.0f).margin(0.01f));

    CHECK_FALSE(raycastHeightfield(field, {0.0f, 10.0f, 0.0f}, {0.0f, 1.0f, 0.0f}).has_value());
    CHECK_FALSE(raycastHeightfield(field, {20.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}).has_value());
}
