// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcasePhysics.cpp
//  Description: The Physics Yard of the Showcase project (Phase 4, physics): a pyramid of crates to knock over, bouncy
//               balls and crates to drop, a heavy scripted ram, and a platform that ferries the player between two
//               ledges. Knocking the pyramid over makes the star appear.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

constexpr float kFloor = 0.12f; // the top of the yard's floor

// A one-metre crate: a cube with a box collider and a rigid body that falls and gets pushed around.
GameObject crate(const Frame& frame, Builder& builder, const GameObject& parent, const std::string& name,
                 const glm::vec3& local)
{
    GameObject object = cube(frame, builder.scene, name, local, glm::vec3(1.0f), builtin::kWoodPlanksMaterial, parent);
    box(object, glm::vec3(1.0f));
    body(object, BodyMotion::Moving, 10.0f, 0.6f, 0.05f);
    return object;
}

void buildYard(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    piece(frame, scene, ShapeKind::Box, "Yard Floor", {0.0f, 0.0f, 0.0f}, {17.0f, kFloor, 17.0f},
          builtin::kConcreteMaterial, parent);
    const struct
    {
        const char* name;
        glm::vec3 at;
        float yaw;
    } fences[] = {
        {"Yard Fence Back", {0.0f, 0.0f, -8.5f}, 0.0f},
        {"Yard Fence Left", {-8.5f, 0.0f, 0.0f}, 90.0f},
        {"Yard Fence Right", {8.5f, 0.0f, 0.0f}, 90.0f},
    };
    for (const auto& fence : fences)
    {
        piece(frame, scene, ShapeKind::Wall, fence.name, fence.at, {17.3f, 1.4f, 0.3f}, builtin::kBrickMaterial, parent,
              fence.yaw);
    }
    sign(builder, "PHYSICS YARD", frame.at(-5.0f, 0.0f, 9.5f), frame.yaw(), parent);
}

// The pyramid of fourteen crates on a slab, and the watcher that notices when it falls.
void buildPyramid(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject slab = piece(frame, scene, ShapeKind::Box, "Pyramid Slab", {0.0f, kFloor, -4.0f}, {4.6f, 0.08f, 4.6f},
                            builder.assets.hazard, parent);
    exhibit(slab, "Rigid bodies",
            "Every crate here is a rigid body: it falls, lands, slides and pushes the others. Knock the pyramid over!",
            "Inspect", 8.0f);

    int number = 1;
    const float base = kFloor + 0.08f;
    for (int x = -1; x <= 1; ++x)
    {
        for (int z = -1; z <= 1; ++z)
        {
            crate(frame, builder, parent, "Crate " + std::to_string(number++),
                  {static_cast<float>(x), base + 0.5f, -4.0f + static_cast<float>(z)});
        }
    }
    for (const float x : {-0.5f, 0.5f})
    {
        for (const float z : {-0.5f, 0.5f})
        {
            crate(frame, builder, parent, "Crate " + std::to_string(number++), {x, base + 1.5f, -4.0f + z});
        }
    }
    crate(frame, builder, parent, "Crate " + std::to_string(number++), {0.0f, base + 2.5f, -4.0f});

    GameObject watcher = scene.createGameObject("Pyramid Watcher");
    watcher.getTransform().position = frame.at(0.0f, 0.0f, -4.0f);
    script(watcher, "ToppleWatcher.lua", {{"count", 14.0}, {"needed", 5.0}});
    watcher.setParent(parent, false);
    star(builder, "Physics", frame.at(0.0f, 1.6f, -6.2f), false, parent);
}

// The ram that slides at the pyramid, a heavy block that cannot be pushed itself (a scripted body).
void buildRam(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject ram = cube(frame, scene, "Ram", {0.0f, kFloor + 0.6f, 0.4f}, {3.0f, 1.2f, 1.2f}, builder.assets.hazard,
                          parent);
    box(ram, glm::vec3(1.0f));
    body(ram, BodyMotion::Scripted);
    interactable(ram, "Send the ram", 4.0f);
    const glm::vec3 direction = frame.at(0.0f, 0.0f, -1.0f) - frame.at(0.0f, 0.0f, 0.0f);
    script(ram, "Pusher.lua",
           {{"dirX", static_cast<double>(direction.x)},
            {"dirZ", static_cast<double>(direction.z)},
            {"distance", 3.3},
            {"speed", 4.0}});
}

// A post with a button, a switched-off sample of what it makes, and the place it appears at.
void buildDispenser(const Frame& frame, Builder& builder, const GameObject& parent, const std::string& what, float x,
                    const Guid& material, bool round)
{
    Scene& scene = builder.scene;
    const std::string sampleName = what + " Template";
    const std::string spawn = what + " Spawn";
    GameObject sample = round ? mesh(scene, builtin::kSphereMesh, material, sampleName, frame.at(x, 4.0f, 1.0f),
                                    glm::vec3(0.8f), parent)
                             : cube(frame, scene, sampleName, {x, 4.0f, 1.0f}, glm::vec3(0.8f), material, parent);
    if (round)
    {
        ball(sample, 0.5f);
    }
    else
    {
        box(sample, glm::vec3(1.0f));
    }
    body(sample, BodyMotion::Moving, round ? 2.0f : 6.0f, round ? 0.3f : 0.6f, round ? 0.85f : 0.05f);
    sample.setActive(false);

    GameObject marker = scene.createGameObject(spawn);
    marker.getTransform().position = frame.at(x, 4.5f, 1.0f);
    marker.setParent(parent, false);

    GameObject post = piece(frame, scene, ShapeKind::Pillar, what + " Dispenser", {x, kFloor, 3.0f}, {0.6f, 1.3f, 0.6f},
                            builtin::kMetalMaterial, parent);
    interactable(post, round ? "Drop a bouncy ball" : "Drop a crate", 3.5f);
    script(post, "Spawner.lua", {{"template", sampleName}, {"spawnAt", spawn}, {"limit", 8.0}});
}

// Two low ledges and a platform that carries the player from one to the other.
void buildFerry(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    constexpr float kTop = kFloor + 0.7f;
    GameObject ledge = piece(frame, scene, ShapeKind::Box, "Ferry Ledge Near", {5.5f, kFloor, 6.0f}, {2.6f, 0.7f, 2.4f},
                            builtin::kConcreteMaterial, parent);
    exhibit(ledge, "Scripted bodies",
            "Jump on, step onto the ferry and ride it. A scripted body follows its Transform and carries whatever stands on it.",
            "Inspect", 6.0f);
    piece(frame, scene, ShapeKind::Box, "Ferry Ledge Far", {5.5f, kFloor, -1.2f}, {2.6f, 0.7f, 2.4f},
          builtin::kConcreteMaterial, parent);
    GameObject ferry = cube(frame, scene, "Ferry", {5.5f, kTop - 0.15f, 2.4f}, {2.6f, 0.3f, 2.4f}, builder.assets.hazard,
                            parent);
    box(ferry, glm::vec3(1.0f));
    body(ferry, BodyMotion::Scripted);
    const glm::vec3 direction = frame.at(0.0f, 0.0f, 1.0f) - frame.at(0.0f, 0.0f, 0.0f);
    script(ferry, "Ferry.lua",
           {{"dirX", static_cast<double>(direction.x)},
            {"dirZ", static_cast<double>(direction.z)},
            {"range", 1.2},
            {"speed", 0.6}});
}

} // namespace

void buildPhysicsYard(Builder& builder)
{
    const Frame frame = Frame::facingHub(kPhysicsYard);
    GameObject root = folder(builder.scene, "Physics Yard");
    buildYard(frame, builder, root);
    buildPyramid(frame, builder, root);
    buildRam(frame, builder, root);
    buildDispenser(frame, builder, root, "Ball", -6.0f, builder.assets.gold, true);
    buildDispenser(frame, builder, root, "Crate", -3.0f, builtin::kWoodPlanksMaterial, false);
    buildFerry(frame, builder, root);
}

} // namespace rm::showcase
