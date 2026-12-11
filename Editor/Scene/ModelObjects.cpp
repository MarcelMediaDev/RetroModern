// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ModelObjects.cpp
//  Description: Implementation of model objects and drop points.
// =====================================================================================================================

#include "Editor/Scene/ModelObjects.h"

#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kMinDownwardRay = 1e-4f;

} // namespace

GameObject createModelObjects(Scene& scene, const ModelDescription& model, std::string_view name,
                              const glm::vec3& position)
{
    GameObject root = scene.createGameObject(name);
    root.getTransform().position = position;
    std::vector<GameObject> created;
    created.reserve(model.nodes.size());
    for (const ModelNode& node : model.nodes)
    {
        GameObject object = scene.createGameObject(node.name);
        TransformComponent& transform = object.getTransform();
        transform.position = node.position;
        transform.rotation = node.rotation;
        transform.scale = node.scale;
        if (node.mesh.isValid())
        {
            object.addComponent<MeshRendererComponent>(MeshRendererComponent{
                .mesh = node.mesh, .material = node.material.isValid() ? node.material : builtin::kDefaultMaterial});
        }
        const GameObject parent = node.parent && *node.parent < created.size() ? created[*node.parent] : root;
        object.setParent(parent, false);
        created.push_back(object);
    }
    return root;
}

std::optional<glm::vec3> surfacePoint(Scene& scene, const ResourceRegistry& resources, const Ray& ray)
{
    if (const std::optional<PickHit> hit = pickObject(scene, resources, ray))
    {
        return ray.origin + ray.direction * hit->distance;
    }
    if (ray.origin.y > 0.0f && ray.direction.y < -kMinDownwardRay)
    {
        return ray.origin + ray.direction * (-ray.origin.y / ray.direction.y);
    }
    return std::nullopt;
}

glm::vec3 dropPoint(Scene& scene, const ResourceRegistry& resources, const Ray& ray, const glm::vec3& fallback)
{
    return surfacePoint(scene, resources, ray).value_or(fallback);
}

} // namespace rm::editor
