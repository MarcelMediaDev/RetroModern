// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Sweep.h
//  Description: Building blocks the shape generators share: moving a flat outline along a straight line to make a solid
//               (wedges, ramps, stairs, walls, platforms).
// =====================================================================================================================

#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <span>

namespace rm::geometry
{

// A plane to draw an outline in: `origin` plus coordinates along `u` and `v` (unit, at right angles). The outline is
// moved along w = cross(u, v).
struct OutlineFrame
{
    glm::vec3 origin{0.0f};
    glm::vec3 u{1.0f, 0.0f, 0.0f};
    glm::vec3 v{0.0f, 1.0f, 0.0f};
};

// Adds the solid made by moving `outline` (a simple polygon, counter-clockwise in the (u, v) plane, at least three
// points) `length` metres along w. The two ends become faces in `capSlot`; the face along outline edge i, from point i
// to point i + 1, uses `edgeSlots[i]`. Faces point outwards. The vertices are new and shared between neighbouring
// faces, so the solid is closed.
void appendExtrusion(PolyMesh& mesh, std::span<const glm::vec2> outline, const OutlineFrame& frame, float length,
                     SurfaceSlot capSlot, std::span<const SurfaceSlot> edgeSlots);

} // namespace rm::geometry
