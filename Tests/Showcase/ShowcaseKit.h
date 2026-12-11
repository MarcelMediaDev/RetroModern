// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseKit.h
//  Description: Small helpers the world builders of the Showcase project share: shapes, meshes, lights, scripts,
//               interactions and bodies in one line each. Everything is placed in world space; folders only group.
// =====================================================================================================================

#pragma once

#include "Editor/Scene/ModelObjects.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Tests/Showcase/ShowcaseBuilder.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec3.hpp>

#include <cmath>
#include <string>
#include <utility>

namespace rm::showcase::kit
{

using geometry::OpeningKind;
using geometry::PathProfile;
using geometry::ShapeKind;

// Where the pavilions stand (the hub is the origin); the ground is at y = 0.
inline constexpr glm::vec3 kShapeGallery{0.0f, 0.0f, -32.0f};
inline constexpr glm::vec3 kLightCourt{27.0f, 0.0f, -16.0f};
inline constexpr glm::vec3 kPhysicsYard{27.0f, 0.0f, 16.0f};
inline constexpr glm::vec3 kAudioGarden{0.0f, 0.0f, 32.0f};
inline constexpr glm::vec3 kScriptLab{-27.0f, 0.0f, 16.0f};
inline constexpr glm::vec3 kVisualLab{-27.0f, 0.0f, -16.0f};

inline GameObject folder(Scene& scene, const std::string& name, GameObject parent = {})
{
    GameObject object = scene.createFolder(name);
    if (parent.isValid())
    {
        object.setParent(parent, false);
    }
    return object;
}

inline void parentTo(GameObject& object, const GameObject& parent)
{
    if (parent.isValid())
    {
        object.setParent(parent, false);
    }
}

inline void turn(GameObject& object, float yawDegrees)
{
    object.getTransform().rotation = glm::angleAxis(glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
}

// A procedural shape of `kind` and `size` with its origin (the middle of its bottom) at `position`, all four surfaces
// made of `material`.
inline GameObject shape(Scene& scene, ShapeKind kind, const std::string& name, const glm::vec3& position,
                        const glm::vec3& size, const Guid& material, const GameObject& parent = {})
{
    GameObject object = editor::createShapeObject(scene, kind, position);
    object.setName(name);
    object.getComponent<ShapeComponent>().size = size;
    auto& materials = object.getComponent<SurfaceMaterialsComponent>();
    materials.top = material;
    materials.sides = material;
    materials.bottom = material;
    materials.trim = material;
    GameObject owner = parent;
    parentTo(object, owner);
    return object;
}

// Gives the top and the sides different materials.
inline void surfaces(GameObject& object, const Guid& top, const Guid& sides)
{
    auto& materials = object.getComponent<SurfaceMaterialsComponent>();
    materials.top = top;
    materials.sides = sides;
    materials.bottom = sides;
    materials.trim = sides;
}

inline GameObject mesh(Scene& scene, const Guid& meshId, const Guid& material, const std::string& name,
                       const glm::vec3& position, const glm::vec3& scale, const GameObject& parent = {})
{
    GameObject object = scene.createGameObject(name);
    object.addComponent<MeshRendererComponent>(MeshRendererComponent{.mesh = meshId, .material = material});
    object.getTransform().position = position;
    object.getTransform().scale = scale;
    GameObject owner = parent;
    parentTo(object, owner);
    return object;
}

// A cube of the built-in mesh, `size` metres across, centred on `position`.
inline GameObject block(Scene& scene, const std::string& name, const glm::vec3& position, const glm::vec3& size,
                        const Guid& material, const GameObject& parent = {})
{
    return mesh(scene, builtin::kCubeMesh, material, name, position, size, parent);
}

inline GameObject light(Scene& scene, LightType type, const std::string& name, const glm::vec3& position,
                        const glm::vec3& color, float intensity, float range, const GameObject& parent = {})
{
    GameObject object = scene.createGameObject(name);
    object.addComponent<LightComponent>(
        LightComponent{.type = type, .color = color, .intensity = intensity, .range = range});
    object.getTransform().position = position;
    GameObject owner = parent;
    parentTo(object, owner);
    return object;
}

inline void script(GameObject& object, const std::string& file, ValueTable values = {})
{
    object.addComponent<ScriptComponent>(ScriptComponent{.script = "Scripts/Lua/" + file, .values = std::move(values)});
}

inline void interactable(GameObject& object, const std::string& prompt, float maxDistance = 3.0f)
{
    object.addComponent<InteractableComponent>(
        InteractableComponent{.prompt = prompt, .maxDistance = maxDistance, .enabled = true});
}

// An object the player can look at: the HUD shows `title` and `body` while it is in view.
inline void exhibit(GameObject& object, const std::string& title, const std::string& body,
                    const std::string& prompt = "Inspect", float maxDistance = 4.0f)
{
    interactable(object, prompt, maxDistance);
    script(object, "Exhibit.lua", {{"title", title}, {"body", body}});
}

inline void box(GameObject& object, const glm::vec3& size, const glm::vec3& offset = glm::vec3(0.0f),
                bool trigger = false)
{
    object.addComponent<ColliderComponent>(
        ColliderComponent{.shape = ColliderShape::Box, .size = size, .offset = offset, .isTrigger = trigger});
}

inline void ball(GameObject& object, float radius, const glm::vec3& offset = glm::vec3(0.0f), bool trigger = false)
{
    object.addComponent<ColliderComponent>(
        ColliderComponent{.shape = ColliderShape::Sphere, .radius = radius, .offset = offset, .isTrigger = trigger});
}

inline void body(GameObject& object, BodyMotion motion, float mass = 1.0f, float friction = 0.5f,
                 float bounciness = 0.0f)
{
    object.addComponent<RigidBodyComponent>(
        RigidBodyComponent{.motion = motion, .mass = mass, .friction = friction, .bounciness = bounciness});
}

// A sound source at the object: spatial unless `distance` is 0.
inline void sound(GameObject& object, const Guid& clip, float volume, bool loop, bool playOnStart, float minDistance,
                  float maxDistance, AudioBus bus = AudioBus::Effects, float pitch = 1.0f)
{
    object.addComponent<AudioSourceComponent>(AudioSourceComponent{.sound = clip,
                                                                   .volume = volume,
                                                                   .pitch = pitch,
                                                                   .loop = loop,
                                                                   .playOnStart = playOnStart,
                                                                   .spatial = maxDistance > 0.0f,
                                                                   .minDistance = minDistance,
                                                                   .maxDistance = maxDistance > 0.0f ? maxDistance : 25.0f,
                                                                   .bus = bus});
}

// A model's objects, at `position`, `scale` times its size.
inline GameObject model(Scene& scene, const ModelDescription& description, const std::string& name,
                        const glm::vec3& position, float scale = 1.0f, const GameObject& parent = {})
{
    GameObject object = editor::createModelObjects(scene, description, name, position);
    object.getTransform().scale = glm::vec3(scale);
    GameObject owner = parent;
    parentTo(object, owner);
    return object;
}

// A sign on two posts: the board shows the sign material for `text`, 3.2 by 0.8 metres, facing +Z turned by `yaw`.
inline GameObject sign(Builder& builder, const std::string& text, const glm::vec3& position, float yawDegrees,
                       const GameObject& parent = {}, float width = 3.2f)
{
    Scene& scene = builder.scene;
    GameObject root = scene.createGameObject("Sign: " + text);
    root.getTransform().position = position;
    turn(root, yawDegrees);
    const float half = width * 0.5f - 0.15f;
    for (const float side : {-half, half})
    {
        GameObject post = shape(scene, ShapeKind::Pillar, "Post", {side, 0.0f, 0.0f}, {0.25f, 1.5f, 0.25f},
                                builtin::kWoodPlanksMaterial);
        post.getComponent<ShapeComponent>().baseAndCap = false;
        post.getComponent<ShapeComponent>().square = true;
        post.setParent(root, false);
    }
    GameObject board = block(scene, "Board", {0.0f, 1.55f, 0.0f}, {width, width / 4.0f, 0.1f},
                             builder.assets.signs.at(text));
    board.setParent(root, false);
    GameObject owner = parent;
    parentTo(root, owner);
    return root;
}

// A pavilion's own coordinates: x to the right, y up, z towards the hub, the origin at the pavilion's centre on the
// ground. `at` turns them into world positions; `yaw` is the turn every object needs to stand the same way.
struct Frame
{
    glm::vec3 centre{0.0f};
    float yawDegrees = 0.0f;

    [[nodiscard]] static Frame facingHub(const glm::vec3& centre)
    {
        return Frame{centre, glm::degrees(std::atan2(-centre.x, -centre.z))};
    }

    [[nodiscard]] glm::vec3 at(float x, float y, float z) const
    {
        const float angle = glm::radians(yawDegrees);
        return centre + glm::vec3(x * std::cos(angle) + z * std::sin(angle), y, -x * std::sin(angle) + z * std::cos(angle));
    }
    [[nodiscard]] glm::vec3 at(const glm::vec3& local) const { return at(local.x, local.y, local.z); }
    [[nodiscard]] float yaw(float local = 0.0f) const { return yawDegrees + local; }
};

// A procedural shape of the pavilion, `local` being the middle of its bottom.
inline GameObject piece(const Frame& frame, Scene& scene, ShapeKind kind, const std::string& name,
                        const glm::vec3& local, const glm::vec3& size, const Guid& material, const GameObject& parent,
                        float localYaw = 0.0f)
{
    GameObject object = shape(scene, kind, name, frame.at(local), size, material, parent);
    turn(object, frame.yaw(localYaw));
    return object;
}

// A cube of the pavilion, `local` being its centre.
inline GameObject cube(const Frame& frame, Scene& scene, const std::string& name, const glm::vec3& local,
                       const glm::vec3& size, const Guid& material, const GameObject& parent, float localYaw = 0.0f)
{
    GameObject object = block(scene, name, frame.at(local), size, material, parent);
    turn(object, frame.yaw(localYaw));
    return object;
}

// One of the seven stars: take it by touching it. `label` names the pavilion it belongs to (Pickup.lua tells the others).
inline GameObject star(Builder& builder, const std::string& label, const glm::vec3& position, bool active = true,
                       const GameObject& parent = {})
{
    GameObject object = model(builder.scene, builder.assets.star, "Star " + label, position, 1.3f, parent);
    ball(object, 1.0f, glm::vec3(0.0f), true);
    script(object, "Pickup.lua",
           {{"event", std::string("starCollected")},
            {"label", label},
            {"sound", builder.assets.chime.toString()},
            {"bob", 0.15}});
    object.setActive(active);
    return object;
}

} // namespace rm::showcase::kit
