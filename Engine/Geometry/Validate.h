// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Validate.h
//  Description: Checks that a polygon mesh is sound enough to triangulate and draw, and keeps within a size budget.
//               Generators and file loaders both run it, so every mesh the engine draws has passed it.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Geometry/PolyMesh.h"

#include <cstdint>

namespace rm::geometry
{

struct ValidationLimits
{
    uint32_t maxFaces = 20000;
    uint32_t maxVertices = 80000;
};

// Fails, with a message a user can act on, when the mesh has no faces, a position that is not finite, a face with fewer
// than three distinct vertices or no area, an index out of range, a surface slot that does not exist, or more faces or
// vertices than the limits allow.
[[nodiscard]] Result<void> validate(const PolyMesh& mesh, const ValidationLimits& limits = {});

} // namespace rm::geometry
