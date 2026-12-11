// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Scene/WorldComponents.h
//  Description: Components of world building: parametric shapes, the materials of their surfaces and the runtime-only
//               meshes generated for them.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Geometry/Shapes.h"

#include <vector>

namespace rm
{

// A solid shape generated from a kind and a size (see geometry::ShapeParams). The GeometrySystem turns it into a
// mesh; the object needs no MeshRendererComponent.
using ShapeComponent = geometry::ShapeParams;

// An object whose shape was made editable: its polygon mesh lives in the geometry library under this GUID (a .rmgeo
// file in the project) and replaces the generated mesh of the object's ShapeComponent, which stays on the object so
// "Reset to shape" can bring it back.
struct EditableMeshComponent
{
    Guid geometry;
};

// A terrain: a square heightfield with four surface layers, held in the terrain library under this GUID (a .rmterrain
// file in the project). The GeometrySystem draws it in chunks; layer n uses the material of surface slot n (top,
// sides, bottom, trim in SurfaceMaterialsComponent), which the editor presents as "Layer 1" to "Layer 4".
struct TerrainComponent
{
    Guid terrain;
};

// A road, wall, fence or boundary swept along a smooth curve through the path object's child objects (in hierarchy
// order; their positions are the control points). The GeometrySystem builds it; see geometry::PathParams.
using PathComponent = geometry::PathParams;

// The material of each surface slot of a shape or editable geometry (nil: the default material) and how large the
// textures are on it.
struct SurfaceMaterialsComponent
{
    Guid top;
    Guid sides;
    Guid bottom;
    Guid trim;
    // The length in metres that one repeat of a texture covers.
    float metresPerTextureRepeat = 1.0f;

    [[nodiscard]] const Guid& material(geometry::SurfaceSlot slot) const
    {
        switch (slot)
        {
        case geometry::SurfaceSlot::Top:
            return top;
        case geometry::SurfaceSlot::Sides:
            return sides;
        case geometry::SurfaceSlot::Bottom:
            return bottom;
        case geometry::SurfaceSlot::Trim:
            return trim;
        }
        return sides;
    }
};

// One drawn piece of a generated mesh: a mesh registered by the GeometrySystem and the material of its surface slot.
struct GeneratedPart
{
    Guid mesh;
    Guid material;
    geometry::SurfaceSlot slot = geometry::SurfaceSlot::Top;
};

// Written by the GeometrySystem on every object that has a ShapeComponent, EditableMeshComponent, TerrainComponent or PathComponent. Never serialized, never shown in the
// inspector: it is derived data, rebuilt whenever the object is loaded or edited.
struct GeneratedMeshComponent
{
    Guid key; // content key of the shape the parts were generated from
    std::vector<GeneratedPart> parts;
};

} // namespace rm
