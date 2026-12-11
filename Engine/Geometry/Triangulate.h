// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Triangulate.h
//  Description: Turns a polygon mesh into triangle meshes, one per surface slot, with normals (flat or smoothed by the
//               mesh's smoothing angle) and texture coordinates measured in metres. The result uses geometry's own
//               types; converting it to the renderer's mesh data happens outside this module.
// =====================================================================================================================

#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <vector>

namespace rm::geometry
{

// Triangles with counter-clockwise front faces. Corners are not shared between faces (they have their own normals and
// texture coordinates), so the arrays have the same length.
struct TriangleMesh
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;
    std::vector<uint32_t> indices; // three per triangle

    [[nodiscard]] std::size_t triangleCount() const { return indices.size() / 3; }
};

// The triangles of the faces that use one surface slot.
struct SurfaceMesh
{
    uint8_t slot = 0; // a SurfaceSlot
    TriangleMesh mesh;
};

struct TriangulateOptions
{
    // How many metres of surface one repeat of a texture covers (> 0). Texture coordinates are the position in metres
    // along the plane the face is most parallel to, divided by this, so a texture keeps its size whatever the size of
    // the surface.
    float metresPerTextureRepeat = 1.0f;
};

// Triangulates every face (ear clipping, so concave faces work) and groups the result by slot in ascending slot order;
// slots without faces are left out. Degenerate faces produce no triangles. The mesh should be valid (see validate()).
[[nodiscard]] std::vector<SurfaceMesh> triangulate(const PolyMesh& mesh, const TriangulateOptions& options = {});

// Appends the triangles of one face as indices into its loop of corners (three per triangle, counter-clockwise); nothing
// for a face without area. The same triangles triangulate() makes, for picking.
void triangulateFace(const PolyMesh& mesh, std::size_t face, std::vector<uint32_t>& cornerIndices);

} // namespace rm::geometry
