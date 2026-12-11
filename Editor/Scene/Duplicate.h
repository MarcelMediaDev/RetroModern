// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Duplicate.h
//  Description: Copies of objects with new GUIDs, ready for CreateObjectsCommand (Edit > Duplicate).
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <span>
#include <string>
#include <vector>

namespace rm
{
class ComponentRegistry;
class Scene;
namespace geometry
{
class GeometryLibrary;
class TerrainLibrary;
} // namespace geometry
} // namespace rm

namespace rm::editor
{

struct DuplicatedObjects
{
    std::string text;        // serializeObjects() text of the copies
    std::vector<Guid> roots; // GUIDs of the copies of `roots`, in the same order
};

// Copies `roots` (objects of `scene`, none inside another) and their descendants with new GUIDs. A copy keeps its
// original's parent; references between copied objects point to the copies. A copy of an object with an editable mesh
// gets its own copy of the mesh in `library`, and one of a terrain its own copy in `terrains`, so editing one never
// changes the other.
[[nodiscard]] DuplicatedObjects duplicateObjects(Scene& scene, std::span<const Guid> roots,
                                                 const ComponentRegistry& registry, geometry::GeometryLibrary& library,
                                                 geometry::TerrainLibrary& terrains);

} // namespace rm::editor
