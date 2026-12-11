// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Assets/PaletteThumbnails.cpp
//  Description: Implementation of the shape and material thumbnails.
// =====================================================================================================================
#include "Editor/Assets/PaletteThumbnails.h"

#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace rm::editor
{

namespace
{

constexpr glm::vec4 kBackground{0.035f, 0.037f, 0.042f, 1.0f};

} // namespace

uint64_t PaletteThumbnails::shapeThumbnail(geometry::ShapeKind kind, const Renderer& renderer)
{
    Entry& entry = m_shapes.at(static_cast<std::size_t>(kind));
    entry.requested = true;
    return entry.rendered ? renderer.outputTexture(kFirstTarget + static_cast<uint32_t>(kind)) : 0;
}

uint64_t PaletteThumbnails::materialThumbnail(std::size_t index, const Renderer& renderer)
{
    Entry& entry = m_materials.at(index);
    entry.requested = true;
    return entry.rendered ? renderer.outputTexture(kMaterialTargets + static_cast<uint32_t>(index)) : 0;
}

void PaletteThumbnails::renderNext(Renderer& renderer, ResourceRegistry& resources, GeometrySystem& geometrySystem)
{
    for (const geometry::ShapeInfo& info : geometry::shapeKinds())
    {
        Entry& entry = m_shapes.at(static_cast<std::size_t>(info.kind));
        if (entry.requested && !entry.rendered)
        {
            render(renderer, resources, geometrySystem, info.kind, Guid(),
                   kFirstTarget + static_cast<uint32_t>(info.kind));
            entry.rendered = true;
            return;
        }
    }
    const std::span<const StarterMaterial> starters = starterMaterials();
    for (std::size_t index = 0; index < starters.size() && index < m_materials.size(); ++index)
    {
        Entry& entry = m_materials[index];
        if (entry.requested && !entry.rendered)
        {
            render(renderer, resources, geometrySystem, geometry::ShapeKind::Box, starters[index].id,
                   kMaterialTargets + static_cast<uint32_t>(index));
            entry.rendered = true;
            return;
        }
    }
}

void PaletteThumbnails::render(Renderer& renderer, ResourceRegistry& resources, GeometrySystem& geometrySystem,
                               geometry::ShapeKind kind, const Guid& material, uint32_t target)
{
    m_scene.clear();
    GameObject object = createShapeObject(m_scene, kind, glm::vec3(0.0f));
    if (material.isValid())
    {
        object.getComponent<SurfaceMaterialsComponent>() =
            SurfaceMaterialsComponent{.top = material, .sides = material, .bottom = material, .trim = material};
    }
    geometrySystem.update(m_scene, renderer, resources, m_library, m_terrains);

    RenderSettings settings = modernLowPolyPreset();
    settings.shadows.reset();
    FrameView frame{.width = ThumbnailCache::kSize,
                    .height = ThumbnailCache::kSize,
                    .clearColor = kBackground,
                    .settings = settings,
                    .output = FrameOutput::Texture,
                    .target = target};
    m_sceneRenderer.buildFrame(m_scene, resources, frame);
    const geometry::Bounds bounds = geometry::boundsOf(geometry::generateShape(geometry::shapeInfo(kind).defaults));
    frame.camera = thumbnailCamera(bounds.min, bounds.max);
    renderer.render(frame);
}

} // namespace rm::editor