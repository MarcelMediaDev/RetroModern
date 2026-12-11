// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/PolyMesh.h
//  Description: The polygon mesh every world shape is built from: shared vertex positions and faces that are loops of
//               vertex indices (usually quads, any simple polygon is allowed), each face assigned to a surface slot.
//               Plus the basic measurements of such a mesh. Knows nothing about the renderer or scenes.
// =====================================================================================================================

#pragma once

#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace rm::geometry
{

// The parts of a shape that can have their own material. Their meaning depends on the shape (a stair's "Top" is its
// treads, a road's "Top" its surface); the editor names them per shape.
enum class SurfaceSlot : uint8_t
{
    Top,
    Sides,
    Bottom,
    Trim,
};
inline constexpr uint32_t kSurfaceSlotCount = 4;

// One face: `count` entries of PolyMesh::corners starting at `first`, counter-clockwise seen from outside.
struct PolyFace
{
    uint32_t first = 0;
    uint32_t count = 0;
    uint8_t slot = 0; // a SurfaceSlot

    bool operator==(const PolyFace&) const = default;
};

struct Bounds
{
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    [[nodiscard]] glm::vec3 size() const { return max - min; }
    [[nodiscard]] glm::vec3 center() const { return (min + max) * 0.5f; }
};

struct PolyMesh
{
    std::vector<glm::vec3> positions;
    std::vector<uint32_t> corners; // vertex indices of all faces, one loop after the other
    std::vector<PolyFace> faces;
    // Neighbouring faces whose normals differ by less than this many degrees are shaded smoothly when the mesh is
    // triangulated; 0 keeps every face flat.
    float smoothAngleDegrees = 0.0f;

    bool operator==(const PolyMesh&) const = default;

    uint32_t addVertex(const glm::vec3& position);
    // Appends a face with the given loop of vertex indices (at least three).
    void addFace(std::span<const uint32_t> loop, SurfaceSlot slot);

    [[nodiscard]] std::size_t faceCount() const { return faces.size(); }
    [[nodiscard]] std::span<const uint32_t> faceCorners(std::size_t face) const;
};

// The face's normal scaled by twice its area (Newell's method, so it also works for slightly non-planar faces).
[[nodiscard]] glm::vec3 faceAreaNormal(const PolyMesh& mesh, std::size_t face);

// Box around every vertex that a face uses; zero for a mesh without faces.
[[nodiscard]] Bounds boundsOf(const PolyMesh& mesh);

// Volume enclosed by the faces (positive when they face outwards). Meaningful for closed meshes.
[[nodiscard]] double signedVolume(const PolyMesh& mesh);

// Every edge is used by exactly one face in each direction, so the surface has no holes and no folds.
[[nodiscard]] bool isClosed(const PolyMesh& mesh);

} // namespace rm::geometry
