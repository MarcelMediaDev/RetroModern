// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/GeometryAssets.h
//  Description: Moves editable meshes between the asset database (.rmgeo files) and the geometry library.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

#include <cstddef>
#include <filesystem>
#include <span>

namespace rm
{
class AssetDatabase;
class Scene;
namespace geometry
{
class GeometryLibrary;
class TerrainLibrary;
} // namespace geometry
} // namespace rm

namespace rm::editor
{

// Where new editable meshes and terrains are saved, relative to the project root.
inline constexpr const char* kGeometryFolder = "Assets/World";

// Copies the meshes of the geometry assets `assetIds` (all geometry assets when empty) into the library. A mesh with
// unsaved edits in the library is kept, and one that already equals the file is not touched, so saving does not make
// the geometry system build the mesh again. Returns how many meshes were loaded.
std::size_t loadGeometryAssets(const AssetDatabase& assets, geometry::GeometryLibrary& library,
                               std::span<const Guid> assetIds = {});

// Writes every mesh that an EditableMeshComponent of `scene` uses and that changed since it was last saved. A new mesh
// gets the file Assets/World/Shape-<guid>.rmgeo and a .meta file holding its GUID; a mesh that came from a file
// overwrites that file. Fails with the first file that cannot be written, leaving the later ones unsaved.
[[nodiscard]] Result<std::size_t> saveChangedGeometry(const std::filesystem::path& projectRoot,
                                                      const AssetDatabase& assets, geometry::GeometryLibrary& library,
                                                      const Scene& scene);

// The same for terrains (.rmterrain assets) and the TerrainComponents of `scene`; new terrains are written to
// Assets/World/Terrain-<guid>.rmterrain.
std::size_t loadTerrainAssets(const AssetDatabase& assets, geometry::TerrainLibrary& library,
                              std::span<const Guid> assetIds = {});
[[nodiscard]] Result<std::size_t> saveChangedTerrains(const std::filesystem::path& projectRoot,
                                                      const AssetDatabase& assets, geometry::TerrainLibrary& library,
                                                      const Scene& scene);

} // namespace rm::editor
