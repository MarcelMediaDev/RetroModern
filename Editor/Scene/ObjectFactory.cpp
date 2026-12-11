// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ObjectFactory.cpp
//  Description: Implementation of the Create menu's objects.
// =====================================================================================================================

#include "Editor/Scene/ObjectFactory.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/SceneCommands.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <string>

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

GameObject createShapeObject(Scene& scene, geometry::ShapeKind kind, const glm::vec3& position)
{
    const geometry::ShapeInfo& info = geometry::shapeInfo(kind);
    GameObject object = scene.createGameObject(info.label);
    object.addComponent<ShapeComponent>(info.defaults);
    // New shapes start as plain concrete, which shows their form better than flat white.
    object.addComponent<SurfaceMaterialsComponent>(SurfaceMaterialsComponent{.top = builtin::kConcreteMaterial,
                                                                             .sides = builtin::kConcreteMaterial,
                                                                             .bottom = builtin::kConcreteMaterial,
                                                                             .trim = builtin::kConcreteMaterial});
    object.getTransform().position = position;
    return object;
}

GameObject createTerrainObject(Scene& scene, geometry::TerrainLibrary& terrains, uint32_t cells, float spacing,
                               const glm::vec3& position)
{
    const Guid id = Guid::generate();
    terrains.set(id, geometry::makeFlatHeightfield(cells, spacing));
    GameObject object = scene.createGameObject("Terrain");
    object.addComponent<TerrainComponent>(TerrainComponent{id});
    constexpr float kMetresPerTextureRepeat = 4.0f;
    object.addComponent<SurfaceMaterialsComponent>(
        SurfaceMaterialsComponent{.top = builtin::kGrassMaterial,
                                  .sides = builtin::kDirtMaterial,
                                  .bottom = builtin::kRockMaterial,
                                  .trim = builtin::kSandMaterial,
                                  .metresPerTextureRepeat = kMetresPerTextureRepeat});
    object.getTransform().position = position;
    return object;
}

GameObject createGroundObject(Scene& scene, const glm::vec3& position)
{
    GameObject object = createShapeObject(scene, geometry::ShapeKind::Box, position);
    object.setName("Ground");
    object.getComponent<ShapeComponent>().size = glm::vec3(8.0f, 0.5f, 8.0f);
    auto& materials = object.getComponent<SurfaceMaterialsComponent>();
    materials.top = builtin::kGrassMaterial;
    materials.sides = builtin::kDirtMaterial;
    materials.bottom = builtin::kDirtMaterial;
    materials.trim = builtin::kDirtMaterial;
    return object;
}

GameObject createPlayerObject(Scene& scene, const glm::vec3& position)
{
    GameObject player = scene.createGameObject("Player");
    player.addComponent<CharacterControllerComponent>();
    player.addComponent<PlayerControllerComponent>();
    player.getTransform().position = position;

    const CharacterControllerComponent& character = player.getComponent<CharacterControllerComponent>();
    GameObject camera = scene.createGameObject("Camera");
    camera.addComponent<CameraComponent>();
    camera.setParent(player, false);
    // The eyes sit a little below the top of the head.
    camera.getTransform().position = {0.0f, character.height - 0.2f, 0.0f};

    GameObject body = createMeshObject(scene, "Body", builtin::kCylinderMesh);
    body.setParent(player, false);
    body.getTransform().position = {0.0f, character.height * 0.5f, 0.0f};
    body.getTransform().scale = {character.radius * 2.0f, character.height, character.radius * 2.0f};
    return player;
}

std::span<const UiKindInfo> uiKinds()
{
    static constexpr std::array kUiKinds{
        UiKindInfo{UiKind::Canvas, "Canvas", "The root of an interface. Panels, text, images and buttons go below it."},
        UiKindInfo{UiKind::Panel, "Panel", "A box of one colour, for backgrounds and frames."},
        UiKindInfo{UiKind::Text, "Text", "Words on the screen."},
        UiKindInfo{UiKind::Button, "Button",
                   "A box with a label that calls the onClick function of its script when it is clicked."},
        UiKindInfo{UiKind::Image, "Image", "A picture. Choose its texture in the Inspector."},
    };
    return kUiKinds;
}

GameObject createUiObject(Scene& scene, UiKind kind)
{
    const auto info = std::ranges::find(uiKinds(), kind, &UiKindInfo::kind);
    GameObject object = scene.createGameObject(info->label);
    if (kind == UiKind::Canvas)
    {
        object.addComponent<UiCanvasComponent>();
        return object;
    }
    UiRectComponent& rect = object.addComponent<UiRectComponent>();
    switch (kind)
    {
    case UiKind::Canvas:
        break;
    case UiKind::Panel:
        rect.width = 120.0f;
        object.addComponent<UiPanelComponent>();
        break;
    case UiKind::Text:
        rect.width = 120.0f;
        rect.height = 16.0f;
        object.addComponent<UiTextComponent>();
        break;
    case UiKind::Button:
    {
        rect.width = 96.0f;
        rect.height = 24.0f;
        object.addComponent<UiButtonComponent>();
        GameObject label = scene.createGameObject("Label");
        label.setParent(object, false);
        label.addComponent<UiRectComponent>().stretch = true;
        label.addComponent<UiTextComponent>().text = "Button";
        break;
    }
    case UiKind::Image:
        object.addComponent<UiImageComponent>();
        break;
    }
    return object;
}

GameObject createPathObject(Scene& scene, geometry::PathProfile profile, const glm::vec3& position)
{
    const geometry::PathProfileInfo& info = geometry::pathProfileInfo(profile);
    GameObject object = scene.createGameObject(info.label);
    object.addComponent<PathComponent>(info.defaults);
    Guid material = builtin::kConcreteMaterial;
    switch (profile)
    {
    case geometry::PathProfile::Road:
        break;
    case geometry::PathProfile::Wall:
        material = builtin::kBrickMaterial;
        break;
    case geometry::PathProfile::Fence:
        material = builtin::kWoodPlanksMaterial;
        break;
    case geometry::PathProfile::Boundary:
        material = builtin::kRockMaterial;
        break;
    }
    constexpr float kMetresPerTextureRepeat = 2.0f;
    object.addComponent<SurfaceMaterialsComponent>(
        SurfaceMaterialsComponent{.top = material,
                                  .sides = material,
                                  .bottom = material,
                                  .trim = material,
                                  .metresPerTextureRepeat = kMetresPerTextureRepeat});
    object.getTransform().position = position;
    return object;
}

void addObjectFromScratch(EditorContext& editor, Scene& scratch, const Guid& id, std::string_view label,
                          const Guid& parent)
{
    editor.history.execute(std::make_unique<CreateObjectsCommand>(
        editor.scene, editor.components, serializeObjects(scratch, std::span(&id, 1), editor.components),
        std::string("Create ") + std::string(label), parent));
    editor.selection.select(id);
}

} // namespace rm::editor
