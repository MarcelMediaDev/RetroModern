// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseScripting.cpp
//  Description: The Lua Lab of the Showcase project (Phase 8, scripting): a hut with a locked door, a key outside, an
//               elevator and a terminal. Every behaviour here is a Lua script: pickups, doors, buttons that send events
//               and platforms that listen to them. The star waits upstairs.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

constexpr float kHalf = 5.0f;     // half the width of the hut
constexpr float kWallHeight = 7.2f;
constexpr float kFloorTop = 0.12f;
constexpr float kUpstairs = 3.6f; // the top of the upper floor

void buildHut(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    piece(frame, scene, ShapeKind::Box, "Hut Floor", {0.0f, 0.0f, 0.0f}, {2 * kHalf, kFloorTop, 2 * kHalf},
          builtin::kWoodPlanksMaterial, parent);
    const struct
    {
        const char* name;
        glm::vec3 at;
        float yaw;
        OpeningKind opening;
    } walls[] = {
        {"Hut Wall Back", {0.0f, 0.0f, -kHalf}, 0.0f, OpeningKind::None},
        {"Hut Wall Left", {-kHalf, 0.0f, 0.0f}, 90.0f, OpeningKind::None},
        {"Hut Wall Right", {kHalf, 0.0f, 0.0f}, 90.0f, OpeningKind::None},
        {"Hut Wall Front", {0.0f, 0.0f, kHalf}, 0.0f, OpeningKind::Door},
    };
    for (const auto& wall : walls)
    {
        GameObject object = piece(frame, scene, ShapeKind::Wall, wall.name, wall.at, {2 * kHalf + 0.3f, kWallHeight, 0.3f},
                                  builtin::kBrickMaterial, parent, wall.yaw);
        auto& params = object.getComponent<ShapeComponent>();
        params.opening = wall.opening;
        params.openingWidth = 2.4f;
        params.openingHeight = 2.8f;
    }
    piece(frame, scene, ShapeKind::Box, "Hut Roof", {0.0f, kWallHeight, 0.0f}, {2 * kHalf + 1.0f, 0.3f, 2 * kHalf + 1.0f},
          builtin::kRoofTilesMaterial, parent);

    // The upper floor at the back, on two pillars, with the star on it.
    piece(frame, scene, ShapeKind::Box, "Upper Floor", {0.0f, kUpstairs - 0.3f, -3.15f}, {2 * kHalf, 0.3f, 3.7f},
          builtin::kWoodPlanksMaterial, parent);
    for (const float x : {-4.4f, 4.4f})
    {
        piece(frame, scene, ShapeKind::Pillar, "Upper Floor Pillar", {x, 0.0f, -1.6f}, {0.6f, kUpstairs - 0.3f, 0.6f},
              builtin::kConcreteMaterial, parent);
    }
    star(builder, "Lua", frame.at(0.0f, kUpstairs + 1.3f, -3.2f), true, parent);

    light(scene, LightType::Point, "Hut Lamp", frame.at(0.0f, 6.2f, 0.0f), {1.0f, 0.85f, 0.6f}, 8.0f, 14.0f, parent);
    sign(builder, "LUA LAB", frame.at(-4.5f, 0.0f, kHalf + 3.5f), frame.yaw(), parent);
}

// The sliding door, locked until the key outside is found.
void buildDoor(const Frame& frame, Builder& builder, const GameObject& parent)
{
    GameObject door = cube(frame, builder.scene, "Hut Door", {0.0f, 1.45f, kHalf + 0.25f}, {2.5f, 2.9f, 0.2f},
                           builtin::kWoodPlanksMaterial, parent);
    box(door, glm::vec3(1.0f));
    body(door, BodyMotion::Scripted);
    interactable(door, "Open the door", 3.5f);
    script(door, "Door.lua", {{"height", 3.1}, {"sound", builder.assets.door.toString()}});

    GameObject key = model(builder.scene, builder.assets.key, "Lab Key", frame.at(-6.5f, 1.0f, 7.5f), 1.4f, parent);
    ball(key, 0.9f, glm::vec3(0.0f), true);
    script(key, "Pickup.lua",
           {{"event", std::string("keyFound")},
            {"label", std::string("key")},
            {"sound", builder.assets.chime.toString()},
            {"bob", 0.12}});
}

// The elevator: a scripted platform, a button below and a button upstairs that both send the same event.
void buildElevator(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    constexpr float kLow = 0.2f; // the platform's centre when down
    GameObject platform = cube(frame, scene, "Elevator", {0.0f, kLow, 0.0f}, {2.6f, 0.3f, 2.6f}, builder.assets.hazard,
                               parent);
    box(platform, glm::vec3(1.0f));
    body(platform, BodyMotion::Scripted);
    script(platform, "Elevator.lua", {{"rise", static_cast<double>(kUpstairs - kLow - 0.15f)}, {"speed", 1.6}});

    const struct
    {
        const char* name;
        glm::vec3 at;
    } buttons[] = {{"Elevator Button Down", {2.1f, kFloorTop, 1.6f}}, {"Elevator Button Up", {2.1f, kUpstairs, -2.4f}}};
    for (const auto& spot : buttons)
    {
        GameObject button = piece(frame, scene, ShapeKind::Pillar, spot.name, spot.at, {0.4f, 1.1f, 0.4f},
                                  builtin::kMetalMaterial, parent);
        interactable(button, "Use the elevator", 3.5f);
        script(button, "EventButton.lua",
               {{"event", std::string("elevator")}, {"sound", builder.assets.click.toString()}});
    }
}

// A desk with a monitor that tells what the lab is.
void buildTerminal(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    piece(frame, scene, ShapeKind::Box, "Terminal Desk", {-3.4f, kFloorTop, 3.4f}, {1.8f, 0.9f, 0.9f},
          builtin::kConcreteMaterial, parent);
    GameObject monitor = cube(frame, scene, "Terminal Monitor", {-3.4f, 1.5f, 3.55f}, {1.4f, 0.9f, 0.14f},
                              builder.assets.screen, parent);
    box(monitor, glm::vec3(1.0f));
    exhibit(monitor, "Lua terminal",
            "Every behaviour in this lab is a Lua script: the key, the door, the elevator and its buttons. Edit one and press Reload Scripts.",
            "Read", 5.0f);
    light(scene, LightType::Point, "Terminal Glow", frame.at(-3.4f, 1.6f, 2.6f), {0.3f, 1.0f, 0.5f}, 3.0f, 5.0f, parent);
}

} // namespace

void buildScriptLab(Builder& builder)
{
    const Frame frame = Frame::facingHub(kScriptLab);
    GameObject root = folder(builder.scene, "Lua Lab");
    buildHut(frame, builder, root);
    buildDoor(frame, builder, root);
    buildElevator(frame, builder, root);
    buildTerminal(frame, builder, root);
}

} // namespace rm::showcase
