// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Shapes.cpp
//  Description: The shape table and the generators that turn shape parameters into polygon meshes.
// =====================================================================================================================

#include "Engine/Geometry/Shapes.h"

#include "Engine/Geometry/Sweep.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace rm::geometry
{

namespace
{

constexpr float kPi = std::numbers::pi_v<float>;
// Faces on one side of a grid are capped so a huge platform with a tiny detail still stays inside the mesh budget.
constexpr int kMaxGridCells = 64;

constexpr std::array<ShapeInfo, 13> kShapes{{
    {ShapeKind::Box,
     "Box",
     "Box",
     "A solid block. Use it for platforms, walls, floors and anything with flat sides.",
     {.kind = ShapeKind::Box, .size = {1.0f, 1.0f, 1.0f}},
     {"Top", "Sides", "Bottom", nullptr}},
    {ShapeKind::Plane,
     "Plane",
     "Plane",
     "A thin flat floor with one surface. Its height is its thickness.",
     {.kind = ShapeKind::Plane, .size = {4.0f, kMinShapeSize, 4.0f}},
     {"Surface", nullptr, nullptr, nullptr}},
    {ShapeKind::Sphere,
     "Sphere",
     "Sphere",
     "A ball. Make it taller or wider to get an egg or a dome.",
     {.kind = ShapeKind::Sphere, .size = {1.0f, 1.0f, 1.0f}},
     {"Surface", nullptr, nullptr, nullptr}},
    {ShapeKind::Cylinder,
     "Cylinder",
     "Cylinder",
     "A round column or drum. More sides make it rounder.",
     {.kind = ShapeKind::Cylinder, .size = {1.0f, 1.0f, 1.0f}},
     {"Top", "Sides", "Bottom", nullptr}},
    {ShapeKind::Wedge,
     "Wedge",
     "Wedge",
     "A block cut in half diagonally from above: a corner piece for roofs and sloping corners.",
     {.kind = ShapeKind::Wedge, .size = {2.0f, 1.0f, 2.0f}},
     {"Top", "Sides", "Bottom", nullptr}},
    {ShapeKind::Ramp,
     "Ramp",
     "Ramp",
     "A slope to walk up. It rises towards the front (the -Z end).",
     {.kind = ShapeKind::Ramp, .size = {2.0f, 1.0f, 4.0f}},
     {"Slope", "Sides", "Bottom", nullptr}},
    {ShapeKind::CurvedRamp,
     "CurvedRamp",
     "Curved Ramp",
     "A slope that bends round a corner while it climbs, filling its box. Lane Width sets how wide the slope is.",
     {.kind = ShapeKind::CurvedRamp, .size = {6.0f, 1.0f, 6.0f}, .angleDegrees = 90.0f, .laneWidth = 2.0f},
     {"Slope", "Sides", "Bottom", nullptr}},
    {ShapeKind::Stairs,
     "Stairs",
     "Stairs",
     "Solid stairs that rise towards the front (the -Z end).",
     {.kind = ShapeKind::Stairs, .size = {1.2f, 1.44f, 2.24f}, .steps = 8},
     {"Steps", "Sides", "Bottom", nullptr}},
    {ShapeKind::Steps,
     "Steps",
     "Steps",
     "Separate slabs that float one above the other, like steps in a tower.",
     {.kind = ShapeKind::Steps, .size = {1.2f, 1.44f, 2.24f}, .steps = 8, .thickness = 0.12f},
     {"Top", "Sides", "Bottom", nullptr}},
    {ShapeKind::Wall,
     "Wall",
     "Wall",
     "A wall, optionally with a door, a window or an arched opening.",
     {.kind = ShapeKind::Wall,
      .size = {4.0f, 3.0f, 0.25f},
      .opening = OpeningKind::None,
      .openingWidth = 1.2f,
      .openingHeight = 2.2f},
     {"Surface", "Edges", "Base", "Opening"}},
    {ShapeKind::Platform,
     "Platform",
     "Platform",
     "A large flat slab made of many small faces, ready to be shaped into hills and dips.",
     {.kind = ShapeKind::Platform, .size = {8.0f, 0.5f, 8.0f}, .detail = 1.0f},
     {"Top", "Sides", "Bottom", nullptr}},
    {ShapeKind::Pillar,
     "Pillar",
     "Pillar",
     "A round or square column, optionally with a wider base and cap.",
     {.kind = ShapeKind::Pillar, .size = {0.5f, 3.0f, 0.5f}, .segments = 12, .square = false, .baseAndCap = true},
     {"Top", "Shaft", "Bottom", "Base and cap"}},
    {ShapeKind::Arch,
     "Arch",
     "Arch",
     "A gateway: a wall with an arched opening.",
     {.kind = ShapeKind::Arch,
      .size = {3.0f, 3.5f, 0.5f},
      .opening = OpeningKind::Arch,
      .openingWidth = 2.0f,
      .openingHeight = 2.8f},
     {"Surface", "Edges", "Base", "Opening"}},
}};

static_assert(kShapes.size() == 13, "Every ShapeKind needs a row in the shape table");

glm::vec3 clampedSize(const glm::vec3& size)
{
    return glm::clamp(size, glm::vec3(kMinShapeSize), glm::vec3(kMaxShapeSize));
}

// The outline of a solid with the slot of the face along each edge.
struct Outline
{
    std::vector<glm::vec2> points;
    std::vector<SurfaceSlot> edges;

    // Adds a point; the face from this point to the next one uses `edgeToNext`.
    void add(glm::vec2 point, SurfaceSlot edgeToNext)
    {
        points.push_back(point);
        edges.push_back(edgeToNext);
    }
};

// Outlines drawn in the plan view, moved up: (u, v) = (x, -z), so "forward" (-Z) is up the page.
OutlineFrame planFrame(float y)
{
    return {.origin = {0.0f, y, 0.0f}, .u = {1.0f, 0.0f, 0.0f}, .v = {0.0f, 0.0f, -1.0f}};
}

// Side profiles (forward distance, height) moved across the width.
OutlineFrame sideFrame(float halfWidth)
{
    return {.origin = {-halfWidth, 0.0f, 0.0f}, .u = {0.0f, 0.0f, -1.0f}, .v = {0.0f, 1.0f, 0.0f}};
}

// Front profiles (across, height) moved through the thickness.
OutlineFrame frontFrame(float halfThickness)
{
    return {.origin = {0.0f, 0.0f, -halfThickness}, .u = {1.0f, 0.0f, 0.0f}, .v = {0.0f, 1.0f, 0.0f}};
}

void extrude(PolyMesh& mesh, const Outline& outline, const OutlineFrame& frame, float length, SurfaceSlot capSlot)
{
    appendExtrusion(mesh, outline.points, frame, length, capSlot, outline.edges);
}

// Adds a face whose loop is turned, if needed, so that it faces towards `outward`. A vertex repeated next to itself
// (a quad that narrows to a point) is dropped.
void addOutward(PolyMesh& mesh, std::vector<uint32_t> loop, const glm::vec3& outward, SurfaceSlot slot)
{
    loop.erase(std::unique(loop.begin(), loop.end()), loop.end());
    if (loop.size() > 1 && loop.front() == loop.back())
    {
        loop.pop_back();
    }
    glm::vec3 normal(0.0f);
    for (std::size_t i = 0; i < loop.size(); ++i)
    {
        normal += glm::cross(mesh.positions[loop[i]], mesh.positions[loop[(i + 1) % loop.size()]]);
    }
    if (glm::dot(normal, outward) < 0.0f)
    {
        std::ranges::reverse(loop);
    }
    mesh.addFace(loop, slot);
}

// Faces that look down and were given the top slot (the lower cap of a prism) become bottom faces.
void retagBottoms(PolyMesh& mesh)
{
    for (std::size_t index = 0; index < mesh.faces.size(); ++index)
    {
        if (mesh.faces[index].slot == static_cast<uint8_t>(SurfaceSlot::Top))
        {
            const glm::vec3 normal = faceAreaNormal(mesh, index);
            if (normal.y < -0.999f * glm::length(normal))
            {
                mesh.faces[index].slot = static_cast<uint8_t>(SurfaceSlot::Bottom);
            }
        }
    }
}

Outline rectangle(float x0, float x1, float y0, float y1, std::array<SurfaceSlot, 4> edges)
{
    Outline outline;
    outline.add({x0, y0}, edges[0]); // bottom
    outline.add({x1, y0}, edges[1]); // right
    outline.add({x1, y1}, edges[2]); // top
    outline.add({x0, y1}, edges[3]); // left
    return outline;
}

Outline ellipse(float radiusX, float radiusZ, int sides, SurfaceSlot edge)
{
    Outline outline;
    for (int i = 0; i < sides; ++i)
    {
        const float angle = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(sides);
        outline.add({radiusX * std::cos(angle), radiusZ * std::sin(angle)}, edge);
    }
    return outline;
}

Outline planRectangle(float halfX, float halfZ, SurfaceSlot edge)
{
    return rectangle(-halfX, halfX, -halfZ, halfZ, {edge, edge, edge, edge});
}

PolyMesh generateBox(const glm::vec3& size)
{
    const float halfWidth = size.x * 0.5f;
    PolyMesh mesh;
    extrude(mesh,
            rectangle(-halfWidth, halfWidth, 0.0f, size.y,
                      {SurfaceSlot::Bottom, SurfaceSlot::Sides, SurfaceSlot::Top, SurfaceSlot::Sides}),
            frontFrame(size.z * 0.5f), size.z, SurfaceSlot::Sides);
    return mesh;
}

// A rectangular grid of top faces at height `y` and the vertex index of every grid point (x index fastest).
struct Grid
{
    int cellsX = 1;
    int cellsZ = 1;
    std::vector<uint32_t> points;

    [[nodiscard]] uint32_t at(int i, int j) const { return points[static_cast<std::size_t>(j * (cellsX + 1) + i)]; }
};

int cellsFor(float length, float detail)
{
    return std::clamp(static_cast<int>(std::ceil(length / std::max(detail, 0.05f))), 1, kMaxGridCells);
}

Grid addTopGrid(PolyMesh& mesh, const glm::vec3& size, float detail)
{
    Grid grid;
    grid.cellsX = cellsFor(size.x, detail);
    grid.cellsZ = cellsFor(size.z, detail);
    for (int j = 0; j <= grid.cellsZ; ++j)
    {
        for (int i = 0; i <= grid.cellsX; ++i)
        {
            const float x = -size.x * 0.5f + size.x * static_cast<float>(i) / static_cast<float>(grid.cellsX);
            const float z = size.z * 0.5f - size.z * static_cast<float>(j) / static_cast<float>(grid.cellsZ);
            grid.points.push_back(mesh.addVertex({x, size.y, z}));
        }
    }
    for (int j = 0; j < grid.cellsZ; ++j)
    {
        for (int i = 0; i < grid.cellsX; ++i)
        {
            addOutward(mesh, {grid.at(i, j), grid.at(i + 1, j), grid.at(i + 1, j + 1), grid.at(i, j + 1)},
                       {0.0f, 1.0f, 0.0f}, SurfaceSlot::Top);
        }
    }
    return grid;
}

PolyMesh generatePlatform(const ShapeParams& params, const glm::vec3& size)
{
    PolyMesh mesh;
    const Grid grid = addTopGrid(mesh, size, params.detail);

    // The edge of the top grid, once round: the sides and the bottom use its vertices so the slab stays closed.
    std::vector<std::pair<int, int>> ring;
    for (int i = 0; i < grid.cellsX; ++i)
    {
        ring.emplace_back(i, 0);
    }
    for (int j = 0; j < grid.cellsZ; ++j)
    {
        ring.emplace_back(grid.cellsX, j);
    }
    for (int i = grid.cellsX; i > 0; --i)
    {
        ring.emplace_back(i, grid.cellsZ);
    }
    for (int j = grid.cellsZ; j > 0; --j)
    {
        ring.emplace_back(0, j);
    }
    std::vector<uint32_t> bottom;
    for (const auto& [i, j] : ring)
    {
        const glm::vec3 top = mesh.positions[grid.at(i, j)];
        bottom.push_back(mesh.addVertex({top.x, 0.0f, top.z}));
    }
    for (std::size_t k = 0; k < ring.size(); ++k)
    {
        const std::size_t next = (k + 1) % ring.size();
        const uint32_t topA = grid.at(ring[k].first, ring[k].second);
        const uint32_t topB = grid.at(ring[next].first, ring[next].second);
        const glm::vec3 middle = (mesh.positions[topA] + mesh.positions[topB]) * 0.5f;
        addOutward(mesh, {topA, topB, bottom[next], bottom[k]}, {middle.x, 0.0f, middle.z}, SurfaceSlot::Sides);
    }
    addOutward(mesh, bottom, {0.0f, -1.0f, 0.0f}, SurfaceSlot::Bottom);
    return mesh;
}

// A plane is usually laid on a floor, so it is a thin slab rather than a sheet: its surface then lies its thickness
// above whatever it rests on instead of in the same plane, where the two would fight over the pixels.
PolyMesh generatePlane(const ShapeParams& params, const glm::vec3& size)
{
    PolyMesh mesh = generatePlatform(params, size);
    for (PolyFace& face : mesh.faces)
    {
        face.slot = static_cast<uint8_t>(SurfaceSlot::Top);
    }
    return mesh;
}

PolyMesh generateRamp(const glm::vec3& size)
{
    // Side profile: forward distance along u (towards -Z), height along v; the slope rises towards the front.
    const float halfLength = size.z * 0.5f;
    Outline outline;
    outline.add({-halfLength, 0.0f}, SurfaceSlot::Bottom);
    outline.add({halfLength, 0.0f}, SurfaceSlot::Sides);
    outline.add({halfLength, size.y}, SurfaceSlot::Top);
    PolyMesh mesh;
    extrude(mesh, outline, sideFrame(size.x * 0.5f), size.x, SurfaceSlot::Sides);
    return mesh;
}

PolyMesh generateWedge(const glm::vec3& size)
{
    // A right triangle in plan, moved up; the slope runs from the highest edge down to the point.
    Outline outline;
    outline.add({-size.x * 0.5f, -size.z * 0.5f}, SurfaceSlot::Sides);
    outline.add({size.x * 0.5f, -size.z * 0.5f}, SurfaceSlot::Sides);
    outline.add({-size.x * 0.5f, size.z * 0.5f}, SurfaceSlot::Sides);
    PolyMesh mesh;
    extrude(mesh, outline, planFrame(0.0f), size.y, SurfaceSlot::Top);
    retagBottoms(mesh);
    return mesh;
}

PolyMesh generateCylinder(const ShapeParams& params, const glm::vec3& size)
{
    PolyMesh mesh;
    extrude(mesh, ellipse(size.x * 0.5f, size.z * 0.5f, params.segments, SurfaceSlot::Sides), planFrame(0.0f), size.y,
            SurfaceSlot::Top);
    retagBottoms(mesh);
    mesh.smoothAngleDegrees = 50.0f;
    return mesh;
}

PolyMesh generateSphere(const ShapeParams& params, const glm::vec3& size)
{
    const int sides = params.segments;
    const int rings = std::max(2, sides / 2);
    const glm::vec3 radius = size * 0.5f;
    PolyMesh mesh;
    const uint32_t bottomPole = mesh.addVertex({0.0f, 0.0f, 0.0f});
    std::vector<std::vector<uint32_t>> rows;
    for (int r = 1; r < rings; ++r)
    {
        const float latitude = kPi * static_cast<float>(r) / static_cast<float>(rings) - kPi * 0.5f;
        const float ringRadius = std::cos(latitude);
        const float y = radius.y + radius.y * std::sin(latitude);
        std::vector<uint32_t>& row = rows.emplace_back();
        for (int k = 0; k < sides; ++k)
        {
            const float angle = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(sides);
            row.push_back(
                mesh.addVertex({radius.x * ringRadius * std::cos(angle), y, -radius.z * ringRadius * std::sin(angle)}));
        }
    }
    const uint32_t topPole = mesh.addVertex({0.0f, size.y, 0.0f});

    for (int k = 0; k < sides; ++k)
    {
        const int next = (k + 1) % sides;
        addOutward(
            mesh, {bottomPole, rows.front()[static_cast<std::size_t>(next)], rows.front()[static_cast<std::size_t>(k)]},
            {0.0f, -1.0f, 0.0f}, SurfaceSlot::Top);
        addOutward(mesh,
                   {topPole, rows.back()[static_cast<std::size_t>(k)], rows.back()[static_cast<std::size_t>(next)]},
                   {0.0f, 1.0f, 0.0f}, SurfaceSlot::Top);
    }
    for (std::size_t r = 0; r + 1 < rows.size(); ++r)
    {
        for (int k = 0; k < sides; ++k)
        {
            const std::size_t a = static_cast<std::size_t>(k);
            const std::size_t b = static_cast<std::size_t>((k + 1) % sides);
            const glm::vec3 middle = (mesh.positions[rows[r][a]] + mesh.positions[rows[r + 1][b]]) * 0.5f;
            addOutward(mesh, {rows[r][a], rows[r][b], rows[r + 1][b], rows[r + 1][a]},
                       {middle.x, middle.y - radius.y, middle.z}, SurfaceSlot::Top);
        }
    }
    mesh.smoothAngleDegrees = 50.0f;
    return mesh;
}

// The turns at which a curved ramp has a cross-section. Its corners lie only there, so the extremes of their cosines
// and sines decide its bounds.
struct CurveTurns
{
    std::vector<float> turns;
    float minCos = 1.0f;
    float minSin = 0.0f;
    float maxSin = 0.0f;
};

CurveTurns curveTurns(float angleDegrees)
{
    CurveTurns result;
    const int pieces = std::max(2, static_cast<int>(std::ceil(angleDegrees / 15.0f)));
    const float angle = angleDegrees * kPi / 180.0f;
    for (int k = 0; k <= pieces; ++k)
    {
        const float turn = angle * static_cast<float>(k) / static_cast<float>(pieces);
        result.turns.push_back(turn);
        result.minCos = std::min(result.minCos, std::cos(turn));
        result.minSin = std::min(result.minSin, std::sin(turn));
        result.maxSin = std::max(result.maxSin, std::sin(turn));
    }
    return result;
}

// The ramp turns along an ellipse whose start lies on +X of its centre and which heads towards -Z. The outer edge's
// half-axes are chosen so that the outer and inner edges together exactly fill the box; the inner edge lies the
// lane width inside the outer one along both axes.
PolyMesh generateCurvedRamp(const ShapeParams& params, const glm::vec3& size)
{
    const float rise = size.y;
    const CurveTurns curve = curveTurns(params.angleDegrees);
    const float minCos = curve.minCos;
    const float outerZ = size.z / (curve.maxSin - curve.minSin);
    // The inner edge keeps this part of the outer edge's size, so it never collapses to a point or a line.
    constexpr float kInnerShare = 0.01f;
    const float laneLimitX = minCos < 0.0f ? (1.0f - kInnerShare) * size.x / (1.0f - minCos)
                                           : (1.0f - kInnerShare) * size.x / (1.0f - kInnerShare * minCos);
    const float lane = std::min({params.laneWidth, laneLimitX, (1.0f - kInnerShare) * outerZ});
    const float outerX = (size.x - lane * std::max(minCos, 0.0f)) / (1.0f - minCos);
    const float innerX = outerX - lane;
    const float innerZ = outerZ - lane;

    const float leftmost = minCos < 0.0f ? outerX * minCos : innerX * minCos;
    const glm::vec3 centre{-(outerX + leftmost) * 0.5f, 0.0f, outerZ * (curve.maxSin + curve.minSin) * 0.5f};
    const auto point = [&](float halfX, float halfZ, float turn, float y)
    { return centre + glm::vec3(halfX * std::cos(turn), y, -halfZ * std::sin(turn)); };

    const int pieces = static_cast<int>(curve.turns.size()) - 1;
    PolyMesh mesh;
    struct Cross
    {
        uint32_t innerBottom;
        uint32_t outerBottom;
        uint32_t innerTop;
        uint32_t outerTop;
    };
    std::vector<Cross> crosses;
    for (int k = 0; k <= pieces; ++k)
    {
        const float fraction = static_cast<float>(k) / static_cast<float>(pieces);
        const float turn = curve.turns[static_cast<std::size_t>(k)];
        Cross cross{mesh.addVertex(point(innerX, innerZ, turn, 0.0f)),
                    mesh.addVertex(point(outerX, outerZ, turn, 0.0f)), 0, 0};
        // The ramp starts at the ground, so its start edge has no height: the top shares the bottom's vertices.
        cross.innerTop = k == 0 ? cross.innerBottom : mesh.addVertex(point(innerX, innerZ, turn, rise * fraction));
        cross.outerTop = k == 0 ? cross.outerBottom : mesh.addVertex(point(outerX, outerZ, turn, rise * fraction));
        crosses.push_back(cross);
    }
    for (int k = 0; k < pieces; ++k)
    {
        const Cross& a = crosses[static_cast<std::size_t>(k)];
        const Cross& b = crosses[static_cast<std::size_t>(k + 1)];
        const glm::vec3 middle = (mesh.positions[a.innerBottom] + mesh.positions[b.outerBottom]) * 0.5f;
        const glm::vec3 outward = glm::normalize(glm::vec3(middle.x - centre.x, 0.0f, middle.z - centre.z));
        addOutward(mesh, {a.innerTop, a.outerTop, b.outerTop, b.innerTop}, {0.0f, 1.0f, 0.0f}, SurfaceSlot::Top);
        addOutward(mesh, {a.innerBottom, a.outerBottom, b.outerBottom, b.innerBottom}, {0.0f, -1.0f, 0.0f},
                   SurfaceSlot::Bottom);
        addOutward(mesh, {a.innerBottom, a.innerTop, b.innerTop, b.innerBottom}, -outward, SurfaceSlot::Sides);
        addOutward(mesh, {a.outerBottom, a.outerTop, b.outerTop, b.outerBottom}, outward, SurfaceSlot::Sides);
    }
    const float end = curve.turns.back();
    addOutward(
        mesh,
        {crosses.back().innerBottom, crosses.back().outerBottom, crosses.back().outerTop, crosses.back().innerTop},
        glm::normalize(glm::vec3(-outerX * std::sin(end), 0.0f, -outerZ * std::cos(end))), SurfaceSlot::Sides);
    return mesh;
}

PolyMesh generateStairs(const ShapeParams& params, const glm::vec3& size)
{
    const int steps = params.steps;
    const float halfLength = size.z * 0.5f;
    const float depth = size.z / static_cast<float>(steps);
    const float riser = size.y / static_cast<float>(steps);
    Outline outline;
    outline.add({-halfLength, 0.0f}, SurfaceSlot::Bottom);
    outline.add({halfLength, 0.0f}, SurfaceSlot::Sides);
    outline.add({halfLength, size.y}, SurfaceSlot::Top);
    for (int k = steps - 1; k >= 0; --k)
    {
        const float start = -halfLength + depth * static_cast<float>(k);
        const float top = riser * static_cast<float>(k + 1);
        if (k > 0)
        {
            outline.add({start, top}, SurfaceSlot::Top);                           // the riser down to the next step
            outline.add({start, riser * static_cast<float>(k)}, SurfaceSlot::Top); // the tread of the step below
        }
        else
        {
            outline.add({start, top}, SurfaceSlot::Sides); // the back of the stairs, down to the floor
        }
    }
    PolyMesh mesh;
    extrude(mesh, outline, sideFrame(size.x * 0.5f), size.x, SurfaceSlot::Sides);
    return mesh;
}

PolyMesh generateSteps(const ShapeParams& params, const glm::vec3& size)
{
    const int steps = params.steps;
    const float halfLength = size.z * 0.5f;
    const float depth = size.z / static_cast<float>(steps);
    const float riser = size.y / static_cast<float>(steps);
    PolyMesh mesh;
    for (int k = 0; k < steps; ++k)
    {
        const float top = riser * static_cast<float>(k + 1);
        // The lowest step stands on the ground; the others float.
        const float slab = k == 0 ? top : std::min(params.thickness, top);
        const float start = -halfLength + depth * static_cast<float>(k);
        extrude(mesh,
                rectangle(start, start + depth, top - slab, top,
                          {SurfaceSlot::Bottom, SurfaceSlot::Sides, SurfaceSlot::Top, SurfaceSlot::Sides}),
                sideFrame(size.x * 0.5f), size.x, SurfaceSlot::Sides);
    }
    return mesh;
}

// One block of a wall: from x0 to x1 and y0 to y1, through the whole thickness.
void addWallPiece(PolyMesh& mesh, const glm::vec3& size, float x0, float x1, float y0, float y1,
                  std::array<SurfaceSlot, 4> edges)
{
    extrude(mesh, rectangle(x0, x1, y0, y1, edges), frontFrame(size.z * 0.5f), size.z, SurfaceSlot::Top);
}

PolyMesh generateWall(const ShapeParams& params, OpeningKind requestedOpening, const glm::vec3& size)
{
    constexpr SurfaceSlot kSides = SurfaceSlot::Sides;
    constexpr SurfaceSlot kBase = SurfaceSlot::Bottom;
    constexpr SurfaceSlot kReveal = SurfaceSlot::Trim;
    const float halfLength = size.x * 0.5f;
    const float openingWidth = std::clamp(params.openingWidth, 0.1f, std::max(0.1f, size.x - 0.2f));
    const float halfOpening = openingWidth * 0.5f;
    // A wall too small to hold the opening stays solid.
    const float neededHeight = (requestedOpening == OpeningKind::Arch ? halfOpening : 0.0f) + 0.4f;
    const bool fits = size.y >= neededHeight && size.x >= 0.4f;
    const OpeningKind opening = fits ? requestedOpening : OpeningKind::None;
    PolyMesh mesh;

    if (opening == OpeningKind::Window)
    {
        const float height = std::clamp(params.openingHeight, 0.1f, std::max(0.1f, size.y - 0.2f));
        const float sill = std::clamp(params.openingSill, 0.0f, std::max(0.0f, size.y - height - 0.1f));
        addWallPiece(mesh, size, -halfLength, -halfOpening, 0.0f, size.y, {kBase, kReveal, kSides, kSides});
        addWallPiece(mesh, size, halfOpening, halfLength, 0.0f, size.y, {kBase, kSides, kSides, kReveal});
        addWallPiece(mesh, size, -halfOpening, halfOpening, 0.0f, sill, {kBase, kSides, kReveal, kSides});
        addWallPiece(mesh, size, -halfOpening, halfOpening, sill + height, size.y, {kReveal, kSides, kSides, kSides});
        return mesh;
    }

    Outline outline;
    if (opening == OpeningKind::None)
    {
        outline.add({-halfLength, 0.0f}, kBase);
        outline.add({halfLength, 0.0f}, kSides);
        outline.add({halfLength, size.y}, kSides);
        outline.add({-halfLength, size.y}, kSides);
    }
    else
    {
        const bool arched = opening == OpeningKind::Arch;
        const float archRise = arched ? halfOpening : 0.0f;
        const float top = std::clamp(params.openingHeight, archRise + 0.1f, std::max(archRise + 0.1f, size.y - 0.1f));
        const float spring = top - archRise;
        outline.add({-halfLength, 0.0f}, kBase);
        outline.add({-halfOpening, 0.0f}, kReveal);
        outline.add({-halfOpening, spring}, kReveal);
        if (arched)
        {
            constexpr int kArchPieces = 8;
            for (int k = 1; k < kArchPieces; ++k)
            {
                const float angle = kPi - kPi * static_cast<float>(k) / static_cast<float>(kArchPieces);
                outline.add({halfOpening * std::cos(angle), spring + archRise * std::sin(angle)}, kReveal);
            }
        }
        outline.add({halfOpening, spring}, kReveal);
        outline.add({halfOpening, 0.0f}, kBase);
        outline.add({halfLength, 0.0f}, kSides);
        outline.add({halfLength, size.y}, kSides);
        outline.add({-halfLength, size.y}, kSides);
    }
    extrude(mesh, outline, frontFrame(size.z * 0.5f), size.z, SurfaceSlot::Top);
    return mesh;
}

void addPrism(PolyMesh& mesh, const ShapeParams& params, float radiusX, float radiusZ, float y0, float y1,
              SurfaceSlot capSlot, SurfaceSlot edgeSlot)
{
    const Outline outline = params.square ? planRectangle(radiusX, radiusZ, edgeSlot)
                                          : ellipse(radiusX, radiusZ, params.segments, edgeSlot);
    extrude(mesh, outline, planFrame(y0), y1 - y0, capSlot);
}

PolyMesh generatePillar(const ShapeParams& params, const glm::vec3& size)
{
    PolyMesh mesh;
    // size is the footprint of the widest part, so the shaft is narrower when there is a base and cap.
    constexpr float kWider = 1.25f;
    const float fit = params.baseAndCap ? 1.0f / kWider : 1.0f;
    const float radiusX = size.x * 0.5f * fit;
    const float radiusZ = size.z * 0.5f * fit;
    if (params.baseAndCap)
    {
        const float piece = std::min(std::max(size.y * 0.08f, 0.02f), size.y * 0.25f);
        addPrism(mesh, params, radiusX * kWider, radiusZ * kWider, 0.0f, piece, SurfaceSlot::Trim, SurfaceSlot::Trim);
        addPrism(mesh, params, radiusX, radiusZ, piece, size.y - piece, SurfaceSlot::Top, SurfaceSlot::Sides);
        addPrism(mesh, params, radiusX * kWider, radiusZ * kWider, size.y - piece, size.y, SurfaceSlot::Trim,
                 SurfaceSlot::Trim);
    }
    else
    {
        addPrism(mesh, params, radiusX, radiusZ, 0.0f, size.y, SurfaceSlot::Top, SurfaceSlot::Sides);
    }
    retagBottoms(mesh);
    mesh.smoothAngleDegrees = params.square ? 0.0f : 50.0f;
    return mesh;
}

// The parameters with every value inside the range the generators handle.
ShapeParams sanitized(const ShapeParams& params)
{
    ShapeParams result = params;
    result.size = clampedSize(params.size);
    result.steps = std::clamp(params.steps, 1, 64);
    result.thickness = std::clamp(params.thickness, 0.02f, 2.0f);
    result.openingWidth = std::clamp(params.openingWidth, 0.1f, kMaxShapeSize);
    result.openingHeight = std::clamp(params.openingHeight, 0.1f, kMaxShapeSize);
    result.openingSill = std::clamp(params.openingSill, 0.0f, kMaxShapeSize);
    result.angleDegrees = std::clamp(params.angleDegrees, 10.0f, 270.0f);
    result.laneWidth = std::clamp(params.laneWidth, kMinShapeSize, kMaxShapeSize);
    result.segments = std::clamp(params.segments, 3, 48);
    result.detail = std::clamp(params.detail, 0.05f, kMaxShapeSize);
    return result;
}

} // namespace

std::span<const ShapeInfo> shapeKinds()
{
    return kShapes;
}

const ShapeInfo& shapeInfo(ShapeKind kind)
{
    for (const ShapeInfo& info : kShapes)
    {
        if (info.kind == kind)
        {
            return info;
        }
    }
    return kShapes.front();
}

bool usesParameter(ShapeKind kind, ShapeParameter parameter)
{
    switch (parameter)
    {
    case ShapeParameter::Steps:
        return kind == ShapeKind::Stairs || kind == ShapeKind::Steps;
    case ShapeParameter::Thickness:
        return kind == ShapeKind::Steps;
    case ShapeParameter::Opening:
        return kind == ShapeKind::Wall;
    case ShapeParameter::OpeningSize:
        return kind == ShapeKind::Wall || kind == ShapeKind::Arch;
    case ShapeParameter::CurveAngle:
    case ShapeParameter::LaneWidth:
        return kind == ShapeKind::CurvedRamp;
    case ShapeParameter::Segments:
        return kind == ShapeKind::Sphere || kind == ShapeKind::Cylinder || kind == ShapeKind::Pillar;
    case ShapeParameter::Detail:
        return kind == ShapeKind::Plane || kind == ShapeKind::Platform;
    case ShapeParameter::Square:
    case ShapeParameter::BaseAndCap:
        return kind == ShapeKind::Pillar;
    }
    return false;
}

bool hasSlope(ShapeKind kind)
{
    return kind == ShapeKind::Ramp || kind == ShapeKind::Stairs || kind == ShapeKind::Steps;
}

float slopeDegrees(const glm::vec3& size)
{
    return glm::degrees(std::atan2(size.y, size.z));
}

float heightForSlope(float length, float degrees)
{
    return std::clamp(length * std::tan(glm::radians(degrees)), kMinShapeSize, kMaxShapeSize);
}

PolyMesh generateShape(const ShapeParams& requested)
{
    const ShapeParams params = sanitized(requested);
    const glm::vec3& size = params.size;
    switch (params.kind)
    {
    case ShapeKind::Box:
        return generateBox(size);
    case ShapeKind::Ramp:
        return generateRamp(size);
    case ShapeKind::Plane:
        return generatePlane(params, size);
    case ShapeKind::Sphere:
        return generateSphere(params, size);
    case ShapeKind::Cylinder:
        return generateCylinder(params, size);
    case ShapeKind::Wedge:
        return generateWedge(size);
    case ShapeKind::CurvedRamp:
        return generateCurvedRamp(params, size);
    case ShapeKind::Stairs:
        return generateStairs(params, size);
    case ShapeKind::Steps:
        return generateSteps(params, size);
    case ShapeKind::Wall:
        return generateWall(params, params.opening, size);
    case ShapeKind::Platform:
        return generatePlatform(params, size);
    case ShapeKind::Pillar:
        return generatePillar(params, size);
    case ShapeKind::Arch:
        return generateWall(params, OpeningKind::Arch, size);
    }
    return generateBox(size);
}

glm::vec2 circularCurvedRampFootprint(float angleDegrees, float outerRadius, float laneWidth)
{
    const CurveTurns curve = curveTurns(sanitized({.angleDegrees = angleDegrees}).angleDegrees);
    return {outerRadius * (1.0f - curve.minCos) + laneWidth * std::max(curve.minCos, 0.0f),
            outerRadius * (curve.maxSin - curve.minSin)};
}

} // namespace rm::geometry
