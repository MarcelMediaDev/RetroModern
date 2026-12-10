// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ObjectFactory.cpp
//  Description: Implementation of the Create menu's objects.
// =====================================================================================================================

#include "Editor/Scene/ObjectFactory.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <array>

namespace rm::editor
{

namespace
{

constexpr std::array kKinds{
    ObjectKindInfo{ObjectKind::Empty, "Empty Object", "An object with only a position, to group or mark things.",
                   false},
    ObjectKindInfo{ObjectKind::Folder, "Folder", "Groups objects in the hierarchy. Has no position of its own.", false},
    ObjectKindInfo{ObjectKind::Cube, "Cube", "A 1 m cube.", true},
    ObjectKindInfo{ObjectKind::Sphere, "Sphere", "A ball 1 m across.", false},
    ObjectKindInfo{ObjectKind::Cylinder, "Cylinder", "A 1 m tall cylinder, 1 m across.", false},
    ObjectKindInfo{ObjectKind::Plane, "Plane", "A flat 10 m square floor.", false},
    ObjectKindInfo{ObjectKind::PointLight, "Point Light", "Light shining in every direction, like a bulb.", true},
    ObjectKindInfo{ObjectKind::SpotLight, "Spot Light", "A cone of light, like a torch. Points down.", false},
    ObjectKindInfo{ObjectKind::DirectionalLight, "Directional Light",
                   "Parallel light from far away, like a second sun. Points down.", false},
    ObjectKindInfo{ObjectKind::Camera, "Camera",
                   "A view the game can show. The first active primary camera in the hierarchy is used.", true},
};
static_assert(
    []
    {
        for (std::size_t index = 0; index < kKinds.size(); ++index)
        {
            if (static_cast<std::size_t>(kKinds[index].kind) != index)
            {
                return false;
            }
        }
        return kKinds.size() == static_cast<std::size_t>(ObjectKind::Camera) + 1;
    }(),
    "kKinds must list every ObjectKind in declaration order");

GameObject createMeshObject(Scene& scene, const char* name, const Guid& mesh)
{
    GameObject object = scene.createGameObject(name);
    object.addComponent<MeshRendererComponent>(
        MeshRendererComponent{.mesh = mesh, .material = builtin::kDefaultMaterial});
    return object;
}

GameObject createLight(Scene& scene, const char* name, LightType type)
{
    GameObject object = scene.createGameObject(name);
    object.addComponent<LightComponent>(LightComponent{.type = type});
    if (type != LightType::Point)
    {
        object.getTransform().rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    }
    return object;
}

} // namespace

std::span<const ObjectKindInfo> objectKinds()
{
    return kKinds;
}

GameObject createObject(Scene& scene, ObjectKind kind, const glm::vec3& position)
{
    const char* name = kKinds[static_cast<std::size_t>(kind)].label;
    GameObject object;
    switch (kind)
    {
    case ObjectKind::Empty:
        object = scene.createGameObject(name);
        break;
    case ObjectKind::Folder:
        return scene.createFolder(name);
    case ObjectKind::Cube:
        object = createMeshObject(scene, name, builtin::kCubeMesh);
        break;
    case ObjectKind::Sphere:
        object = createMeshObject(scene, name, builtin::kSphereMesh);
        break;
    case ObjectKind::Cylinder:
        object = createMeshObject(scene, name, builtin::kCylinderMesh);
        break;
    case ObjectKind::Plane:
        object = createMeshObject(scene, name, builtin::kPlaneMesh);
        break;
    case ObjectKind::PointLight:
        object = createLight(scene, name, LightType::Point);
        break;
    case ObjectKind::SpotLight:
        object = createLight(scene, name, LightType::Spot);
        break;
    case ObjectKind::DirectionalLight:
        object = createLight(scene, name, LightType::Directional);
        break;
    case ObjectKind::Camera:
        object = scene.createGameObject(name);
        object.addComponent<CameraComponent>();
        break;
    }
    object.getTransform().position = position;
    return object;
}

} // namespace rm::editor
