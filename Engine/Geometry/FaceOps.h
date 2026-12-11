// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/FaceOps.h
//  Description: Working with whole faces of a polygon mesh: picking, flat regions, push/pull and extrude.
// =====================================================================================================================
#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace rm::geometry
{

struct FaceHit
{
    uint32_t face = 0;
    float distance = 0.0f; // in multiples of the ray direction
};

// The nearest face the ray meets (from either side); empty when it misses. `direction` need not be unit length.
[[nodiscard]] std::optional<FaceHit> raycastFaces(const PolyMesh& mesh, const glm::vec3& origin,
                                                  const glm::vec3& direction);

// `seed` and every face reachable from it across shared edges whose normal differs from the seed's by at most
// `maxAngleDegrees`; the seed comes first.
[[nodiscard]] std::vector<uint32_t> flatRegion(const PolyMesh& mesh, uint32_t seed, float maxAngleDegrees);

// The unit direction the faces mostly face (their area-weighted average); zero when they have no area.
[[nodiscard]] glm::vec3 regionNormal(const PolyMesh& mesh, const std::vector<uint32_t>& faces);

// The average of the points the faces use; zero for no faces.
[[nodiscard]] glm::vec3 regionCentre(const PolyMesh& mesh, const std::vector<uint32_t>& faces);

// The edges of the region that are not shared with another face of the region, as pairs of point indices in the
// direction the region's faces run them.
[[nodiscard]] std::vector<std::pair<uint32_t, uint32_t>> regionOutline(const PolyMesh& mesh,
                                                                       const std::vector<uint32_t>& faces);

// Moves every point the faces use by `distance` along `normal` (positive: outwards). Neighbouring faces stretch.
[[nodiscard]] PolyMesh pushPullFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces,
                                     const glm::vec3& normal, float distance);

// Like pushPullFaces, but the faces leave the rest of the surface behind: they get copies of their points, and new
// side faces (slot Sides) join their outline to the old one. The faces keep their indices. Positive distances build
// out, negative ones dig in.
[[nodiscard]] PolyMesh extrudeFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces,
                                    const glm::vec3& normal, float distance);

} // namespace rm::geometry