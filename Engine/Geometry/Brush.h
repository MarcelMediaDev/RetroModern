// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Brush.h
//  Description: Brush maths: how raising, smoothing, flattening and inflating move the points of a mesh.
// =====================================================================================================================
#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <vector>

namespace rm::geometry
{

enum class BrushKind : uint8_t
{
    Raise,   // moves points along the stroke's surface direction (down when inverted)
    Smooth,  // moves points towards the average of their neighbours
    Flatten, // moves points onto the plane the stroke started on
    Inflate, // moves points along their own surface direction (inwards when inverted)
};

struct BrushSettings
{
    BrushKind kind = BrushKind::Raise;
    float radius = 1.0f;   // in the mesh's units
    float strength = 1.0f; // Raise and Inflate: units per second at the centre; Smooth and Flatten: how fast
    float softness = 0.5f; // 0 affects every point in the circle equally, 1 fades from the centre
    bool invert = false;
};

// How much of the brush's effect a point `distance` from the centre gets, 1 at the centre down to 0 at the radius.
[[nodiscard]] float brushWeight(float distance, float radius, float softness);

// Which points are neighbours and which faces use each point; built once per stroke.
class MeshLinks
{
public:
    explicit MeshLinks(const PolyMesh& mesh);

    // True when the mesh still has the shape the links were built for (same points and faces).
    [[nodiscard]] bool matches(const PolyMesh& mesh) const;

    [[nodiscard]] const std::vector<uint32_t>& neighbours(uint32_t point) const { return m_neighbours[point]; }
    [[nodiscard]] const std::vector<uint32_t>& faces(uint32_t point) const { return m_faces[point]; }

private:
    std::vector<std::vector<uint32_t>> m_neighbours;
    std::vector<std::vector<uint32_t>> m_faces;
    std::size_t m_faceCount = 0;
};

struct PointMove
{
    uint32_t point = 0;
    glm::vec3 position{0.0f}; // where the brush puts it
};

// One step of a stroke lasting `seconds`, with the brush at `centre` on a surface facing `normal` (unit length; Raise
// and Flatten use it). Flatten levels points to the plane through `anchor`, the first point of the stroke. Returns the points to move. Empty when nothing moves, or when moving them would flatten a face
// to nothing (which the mesh could not be saved with).
[[nodiscard]] std::vector<PointMove> brushStep(const PolyMesh& mesh, const MeshLinks& links,
                                               const BrushSettings& settings, const glm::vec3& centre,
                                               const glm::vec3& anchor, const glm::vec3& normal, float seconds);

} // namespace rm::geometry