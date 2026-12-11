// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Sweep.cpp
//  Description: Extruding outlines into closed solids.
// =====================================================================================================================

#include "Engine/Geometry/Sweep.h"

#include "Engine/Core/Assert.h"

#include <glm/geometric.hpp>

#include <array>
#include <vector>

namespace rm::geometry
{

void appendExtrusion(PolyMesh& mesh, std::span<const glm::vec2> outline, const OutlineFrame& frame, float length,
                     SurfaceSlot capSlot, std::span<const SurfaceSlot> edgeSlots)
{
    RM_ASSERT(outline.size() >= 3, "An outline needs at least three points");
    RM_ASSERT(edgeSlots.size() == outline.size(), "Every outline edge needs a surface slot");
    const std::size_t n = outline.size();
    const glm::vec3 along = glm::cross(frame.u, frame.v) * length;

    std::vector<uint32_t> start(n);
    std::vector<uint32_t> end(n);
    for (std::size_t i = 0; i < n; ++i)
    {
        const glm::vec3 point = frame.origin + frame.u * outline[i].x + frame.v * outline[i].y;
        start[i] = mesh.addVertex(point);
        end[i] = mesh.addVertex(point + along);
    }

    // The start cap faces against the direction of travel, so its loop runs the other way round.
    std::vector<uint32_t> reversed(start.rbegin(), start.rend());
    mesh.addFace(reversed, capSlot);
    mesh.addFace(end, capSlot);

    for (std::size_t i = 0; i < n; ++i)
    {
        const std::size_t next = (i + 1) % n;
        const std::array<uint32_t, 4> quad{start[i], start[next], end[next], end[i]};
        mesh.addFace(quad, edgeSlots[i]);
    }
}

} // namespace rm::geometry
