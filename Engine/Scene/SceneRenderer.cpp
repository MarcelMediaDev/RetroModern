// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneRenderer.cpp
//  Description: Walks the active part of a scene's hierarchy and collects draws, lights and the camera.
// =====================================================================================================================

#include "Engine/Scene/SceneRenderer.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/UI/WorldScreens.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

namespace rm
{

namespace
{

glm::vec3 worldPosition(const glm::mat4& world)
{
    return glm::vec3(world[3]);
}

glm::vec3 worldForward(const glm::mat4& world)
{
    return glm::normalize(-glm::vec3(world[2]));
}

glm::quat worldRotation(const glm::mat4& world)
{
    return glm::normalize(
        glm::quat_cast(glm::mat3(glm::normalize(glm::vec3(world[0])), glm::normalize(glm::vec3(world[1])),
                                 glm::normalize(glm::vec3(world[2])))));
}

} // namespace

Camera sceneCamera(const CameraComponent& camera, const glm::mat4& world)
{
    return Camera{.position = worldPosition(world),
                  .rotation = worldRotation(world),
                  .verticalFov = camera.verticalFov,
                  .nearPlane = camera.nearPlane,
                  .farPlane = camera.farPlane};
}

std::optional<DrawnResources> drawnResources(const MeshRendererComponent& meshRenderer,
                                             const ResourceRegistry& resources)
{
    return drawnResources(meshRenderer.mesh, meshRenderer.material, resources);
}

std::optional<DrawnResources> drawnResources(const Guid& mesh, const Guid& material, const ResourceRegistry& resources)
{
    if (!mesh.isValid())
    {
        return std::nullopt;
    }
    DrawnResources drawn{.meshId = mesh, .mesh = resources.findMesh(mesh)};
    if (drawn.mesh.isValid())
    {
        drawn.material = resources.findMaterial(material.isValid() ? material : builtin::kDefaultMaterial);
    }
    else
    {
        drawn.meshId = builtin::kErrorMesh;
        drawn.mesh = resources.findMesh(builtin::kErrorMesh);
        drawn.substituted = true;
    }
    if (!drawn.material.isValid())
    {
        drawn.material = resources.findMaterial(builtin::kErrorMaterial);
        drawn.substituted = true;
    }
    if (!drawn.mesh.isValid() || !drawn.material.isValid())
    {
        return std::nullopt;
    }
    return drawn;
}

bool SceneRenderer::buildFrame(Scene& scene, const ResourceRegistry& resources, FrameView& frame, WorldScreens* screens)
{
    Scene* const scenes[] = {&scene};
    return buildFrame(scenes, resources, frame, screens);
}

bool SceneRenderer::buildFrame(std::span<Scene* const> scenes, const ResourceRegistry& resources, FrameView& frame, WorldScreens* screens)
{
    RM_ASSERT(!scenes.empty(), "buildFrame needs at least one scene");
    m_draws.clear();
    m_lights.clear();
    bool foundCamera = false;
    for (Scene* scene : scenes)
    {
        collect(*scene, resources, frame, foundCamera, screens);
    }
    if (screens)
        screens->camera(frame.camera);
    frame.hasDocumentSurface = screens && screens->hasCollectedSurface();
    frame.draws = m_draws;
    frame.lights = m_lights;
    if (!scenes.empty())
    {
        frame.sky = scenes.front()->environment().sky;
        frame.settings.fog = scenes.front()->environment().fog;
    }
    return foundCamera;
}

void SceneRenderer::collect(Scene& scene, const ResourceRegistry& resources, FrameView& frame, bool& foundCamera, WorldScreens* screens)
{
    scene.updateWorldTransforms();
    std::unordered_set<Guid>& reportedMissing = m_reportedMissing[&scene];
    const entt::registry& registry = scene.registry();

    // Depth-first in hierarchy order, skipping inactive objects and everything below them.
    std::vector<Guid> pending(scene.rootObjects().rbegin(), scene.rootObjects().rend());
    while (!pending.empty())
    {
        const Guid id = pending.back();
        pending.pop_back();
        const GameObject object = scene.findByGuid(id);
        const entt::entity entity = object.entity();
        if (!registry.get<MetadataComponent>(entity).active)
        {
            continue;
        }
        const auto& children = registry.get<HierarchyComponent>(entity).children;
        pending.insert(pending.end(), children.rbegin(), children.rend());
        const glm::mat4& world = registry.get<WorldTransformComponent>(entity).matrix;

        if (const auto* meshRenderer = registry.try_get<MeshRendererComponent>(entity))
        {
            const std::optional<DrawnResources> drawn = drawnResources(*meshRenderer, resources);
            if (drawn)
            {
                const auto material = screens ? screens->surface(id, drawn->meshId, world, resources, drawn->material) : drawn->material;
                const auto& mask = frame.settings.groundMask;
                const bool masked = mask && !drawn->substituted && material == drawn->material &&
                    (meshRenderer->material == mask->materials[0] || meshRenderer->material == mask->materials[1]);
                m_draws.push_back(DrawItem{drawn->mesh, material, world, masked});
            }
            const bool missing = drawn ? drawn->substituted : meshRenderer->mesh.isValid();
            if (missing && reportedMissing.insert(id).second)
            {
                const char* what = resources.findMesh(meshRenderer->mesh).isValid() ? "material" : "mesh";
                RM_LOG_WARN("Scene", "Object '{}' {}: its {} is not registered",
                            registry.get<MetadataComponent>(entity).name,
                            drawn ? "is drawn with the error stand-in" : "is not drawn", what);
            }
        }
        if (const auto* generated = registry.try_get<GeneratedMeshComponent>(entity))
        {
            for (const GeneratedPart& part : generated->parts)
            {
                if (const std::optional<DrawnResources> drawn = drawnResources(part.mesh, part.material, resources))
                {
                    m_draws.push_back(DrawItem{drawn->mesh, drawn->material, world});
                }
            }
        }
        if (const auto* light = registry.try_get<LightComponent>(entity))
        {
            m_lights.push_back(Light{.type = light->type,
                                     .position = worldPosition(world),
                                     .direction = worldForward(world),
                                     .color = light->color,
                                     .intensity = light->intensity,
                                     .range = light->range,
                                     .innerConeAngle = light->innerConeAngle,
                                     .outerConeAngle = light->outerConeAngle,
                                     .castsShadows = light->castsShadows});
        }
        if (const auto* camera = registry.try_get<CameraComponent>(entity); camera && camera->primary && !foundCamera)
        {
            foundCamera = true;
            frame.camera = sceneCamera(*camera, world);
        }
    }
}

} // namespace rm
