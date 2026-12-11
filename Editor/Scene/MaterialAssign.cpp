// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/MaterialAssign.cpp
//  Description: Implementation of dropping a material on a surface.
// =====================================================================================================================
#include "Editor/Scene/MaterialAssign.h"

#include "Editor/Commands/SceneCommands.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <array>
#include <format>
#include <string_view>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr std::array<std::string_view, geometry::kSurfaceSlotCount> kSlotProperties{"top", "sides", "bottom", "trim"};

// A shape's own surface only counts as a target when it has the Surface Materials to set.
bool takesSurfaceMaterial(const GameObject& object, geometry::SurfaceSlot slot)
{
    if (!object.hasComponent<SurfaceMaterialsComponent>() || !object.hasComponent<ShapeComponent>())
    {
        return false;
    }
    return geometry::shapeInfo(object.getComponent<ShapeComponent>().kind)
               .slotNames[static_cast<std::size_t>(slot)] != nullptr;
}

} // namespace

std::optional<MaterialTarget> materialTarget(Scene& scene, const ResourceRegistry& resources, const Ray& ray)
{
    const std::optional<PickHit> hit = pickObject(scene, resources, ray);
    if (!hit)
    {
        return std::nullopt;
    }
    const GameObject object = scene.findByGuid(hit->object);
    if (!object.isValid())
    {
        return std::nullopt;
    }
    if (hit->slot && takesSurfaceMaterial(object, *hit->slot))
    {
        return MaterialTarget{.object = hit->object, .slot = hit->slot};
    }
    if (!hit->slot && object.hasComponent<MeshRendererComponent>())
    {
        return MaterialTarget{.object = hit->object, .slot = std::nullopt};
    }
    return std::nullopt;
}

std::string describeTarget(Scene& scene, const MaterialTarget& target)
{
    const GameObject object = scene.findByGuid(target.object);
    if (!object.isValid())
    {
        return {};
    }
    if (target.slot && object.hasComponent<ShapeComponent>())
    {
        const char* surface = geometry::shapeInfo(object.getComponent<ShapeComponent>().kind)
                                  .slotNames[static_cast<std::size_t>(*target.slot)];
        if (surface != nullptr)
        {
            return std::format("{} of {}", surface, object.name());
        }
    }
    return object.name();
}

std::unique_ptr<ICommand> assignMaterialCommand(Scene& scene, const ComponentRegistry& components,
                                                const MaterialTarget& target, const Guid& material)
{
    const GameObject object = scene.findByGuid(target.object);
    if (!object.isValid())
    {
        return nullptr;
    }
    if (target.slot)
    {
        if (!takesSurfaceMaterial(object, *target.slot))
        {
            return nullptr;
        }
        const SurfaceMaterialsComponent& surfaces = object.getComponent<SurfaceMaterialsComponent>();
        return std::make_unique<SetPropertiesCommand>(
            scene, components, target.object, "SurfaceMaterials",
            std::vector{PropertyChange{std::string(kSlotProperties[static_cast<std::size_t>(*target.slot)]),
                                       surfaces.material(*target.slot), material}});
    }
    if (!object.hasComponent<MeshRendererComponent>())
    {
        return nullptr;
    }
    return std::make_unique<SetPropertiesCommand>(
        scene, components, target.object, "MeshRenderer",
        std::vector{PropertyChange{"material", object.getComponent<MeshRendererComponent>().material, material}});
}

} // namespace rm::editor