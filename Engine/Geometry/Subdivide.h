// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Subdivide.h
//  Description: Splitting faces into smaller ones, so brushes have points to move.
// =====================================================================================================================
#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <cstdint>
#include <vector>

namespace rm::geometry
{

// Splits every face into one quad per corner: new points at the middle of each edge and of each face. Neighbouring
// faces share the new edge points, so the surface stays closed. Flat faces stay flat and the shape is unchanged. Every
// original point keeps its index.
[[nodiscard]] PolyMesh subdivide(const PolyMesh& mesh);

// Splits only the listed faces (indices into mesh.faces). Their neighbours get an extra point on the shared edge, so
// the surface stays closed, and are rebuilt as larger faces with that point on their boundary.
[[nodiscard]] PolyMesh subdivideFaces(const PolyMesh& mesh, const std::vector<uint32_t>& faces);

// Splits all faces again and again until no edge is longer than `maxEdgeLength`, stopping early before the mesh
// would have more than `maxFaces` faces or after a few rounds.
[[nodiscard]] PolyMesh subdivideToEdgeLength(const PolyMesh& mesh, float maxEdgeLength, uint32_t maxFaces);

// The length of the longest edge of any face; 0 for a mesh without faces.
[[nodiscard]] float longestEdge(const PolyMesh& mesh);

} // namespace rm::geometry