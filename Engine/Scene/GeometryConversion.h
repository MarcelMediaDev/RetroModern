// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Scene/GeometryConversion.h
//  Description: The one place where the geometry module's output becomes the renderer's mesh data.
// =====================================================================================================================

#pragma once

#include "Engine/Geometry/Triangulate.h"
#include "Engine/Renderer/RenderTypes.h"

namespace rm
{

// Vertices get white vertex colours; the triangle list keeps its winding (counter-clockwise from outside).
[[nodiscard]] MeshData toMeshData(const geometry::TriangleMesh& mesh);

} // namespace rm
