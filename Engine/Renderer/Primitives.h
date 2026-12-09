// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Primitives.h
//  Description: Generators for built-in primitive meshes (cube, plane, sphere, cylinder). Each is centred on the
//               origin, has outward normals, UVs and white vertex colour, and uses counter-clockwise front faces.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <cstdint>

namespace rm::primitives
{

// Axis-aligned cube with flat faces (4 vertices per face).
[[nodiscard]] MeshData cube(float size = 1.0f);

// Square in the XZ plane facing +Y, split into `subdivisions` x `subdivisions` cells (minimum 1).
[[nodiscard]] MeshData plane(float size = 1.0f, uint32_t subdivisions = 1);

// UV sphere with smooth normals. `segments` around the Y axis (minimum 3), `rings` from pole to pole (minimum 2).
[[nodiscard]] MeshData sphere(float radius = 0.5f, uint32_t segments = 16, uint32_t rings = 12);

// Cylinder along the Y axis with smooth sides and flat caps. `segments` around the axis (minimum 3).
[[nodiscard]] MeshData cylinder(float radius = 0.5f, float height = 1.0f, uint32_t segments = 16);

} // namespace rm::primitives
