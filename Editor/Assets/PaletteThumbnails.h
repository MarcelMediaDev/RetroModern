// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Assets/PaletteThumbnails.h
//  Description: Thumbnails of the shape kinds and the starter materials for the Shapes panel, rendered from a small
//  private scene.
// =====================================================================================================================
#pragma once

#include "Editor/Assets/Thumbnails.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Core/Guid.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace rm
{
class Renderer;
class ResourceRegistry;
} // namespace rm

namespace rm::editor
{

class PaletteThumbnails
{
public:
    // Renderer targets of the thumbnails; far above the targets the model thumbnails count up through.
    static constexpr uint32_t kFirstTarget = 0x10000;

    // The texture with the kind's thumbnail, or 0 until it is rendered; asks for it to be rendered.
    [[nodiscard]] uint64_t shapeThumbnail(geometry::ShapeKind kind, const Renderer& renderer);
    // The same for the starter material at `index` of starterMaterials(), drawn on a box.
    [[nodiscard]] uint64_t materialThumbnail(std::size_t index, const Renderer& renderer);

    // Renders one thumbnail that was asked for. Call once per frame, outside the UI's drawing. `geometrySystem` must be
    // the system that registers the shapes of the edited scenes in `resources`: shape meshes are registered under GUIDs
    // derived from their content, so a second system would collide with it on every shape both draw.
    void renderNext(Renderer& renderer, ResourceRegistry& resources, GeometrySystem& geometrySystem);

private:
    struct Entry
    {
        bool requested = false;
        bool rendered = false;
    };

    static constexpr std::size_t kMaterialEntries = 32;
    static constexpr uint32_t kMaterialTargets = kFirstTarget + 0x100;

    // Renders `kind` at its default size with `material` on every surface (the shape's own when nil).
    void render(Renderer& renderer, ResourceRegistry& resources, GeometrySystem& geometrySystem,
                geometry::ShapeKind kind, const Guid& material, uint32_t target);

    std::array<Entry, 32> m_shapes;
    std::array<Entry, kMaterialEntries> m_materials;
    // The shape is built like any scene's shape: a Shape component the geometry system turns into meshes.
    Scene m_scene;
    geometry::GeometryLibrary m_library;
    geometry::TerrainLibrary m_terrains;
    SceneRenderer m_sceneRenderer;
};

} // namespace rm::editor