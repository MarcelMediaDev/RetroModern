// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseVisual.cpp
//  Description: The Visual Lab of the Showcase project (Phase 8, visual scripting): objects driven by node graphs
//               (.rmgraph) instead of Lua text. The graphs themselves are written by ShowcaseGraphs.cpp. Pressing the
//               crystal button three times makes the star appear.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

// A small stone with a few words about the object next to it (graph objects have a script already, so the words sit
// on their own object).
void plaque(const Frame& frame, Builder& builder, const GameObject& parent, const std::string& title,
            const std::string& body, float x, float z)
{
    GameObject stone = piece(frame, builder.scene, ShapeKind::Box, "Plaque: " + title, {x, 0.12f, z}, {1.2f, 0.7f, 0.5f},
                             builtin::kConcreteMaterial, parent);
    exhibit(stone, title, body, "Read", 6.0f);
}

void buildExhibits(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    constexpr float kRow = 3.0f;

    GameObject gem = model(scene, builder.assets.crystal, "Bobbing Gem", frame.at(-5.6f, 1.4f, kRow), 1.3f, parent);
    script(gem, "Bobbing.rmgraph", {{"height", 0.35}, {"speed", 2.0}});
    plaque(frame, builder, parent, "Bobbing.rmgraph",
           "A visual script: on Update it moves the gem up and down with a sine. No code, only nodes.", -5.6f, kRow + 2.0f);

    GameObject orb = mesh(scene, builtin::kSphereMesh, builder.assets.gold, "Pulsing Orb", frame.at(-1.9f, 1.4f, kRow),
                          glm::vec3(1.0f), parent);
    script(orb, "Pulse.rmgraph");
    plaque(frame, builder, parent, "Pulse.rmgraph",
           "This graph sets the scale of the object every frame. Its settings (speed, amount) show up in the Inspector.",
           -1.9f, kRow + 2.0f);

    GameObject lamp = mesh(scene, builtin::kSphereMesh, builtin::kDefaultMaterial, "Rainbow Lamp", frame.at(1.9f, 2.0f, kRow),
                           glm::vec3(0.8f), parent);
    lamp.addComponent<LightComponent>(
        LightComponent{.type = LightType::Point, .color = {1.0f, 0.2f, 0.2f}, .intensity = 12.0f, .range = 9.0f});
    script(lamp, "Rainbow.rmgraph");
    piece(frame, scene, ShapeKind::Pillar, "Rainbow Lamp Post", {1.9f, 0.12f, kRow}, {0.4f, 1.6f, 0.4f},
          builtin::kMetalMaterial, parent);
    plaque(frame, builder, parent, "Rainbow.rmgraph",
           "Three sine waves a third of a turn apart become red, green and blue. It sets the colour of this Light.",
           1.9f, kRow + 2.0f);

    // The pressure pad: the graph switches the lamp on while something stands on it.
    piece(frame, scene, ShapeKind::Box, "Pressure Pad", {5.6f, 0.12f, kRow}, {2.4f, 0.1f, 2.4f}, builder.assets.hazard,
          parent);
    GameObject trigger = scene.createGameObject("Pad Trigger");
    trigger.getTransform().position = frame.at(5.6f, 0.0f, kRow);
    box(trigger, {2.2f, 2.0f, 2.2f}, {0.0f, 1.0f, 0.0f}, true);
    script(trigger, "Pad.rmgraph");
    trigger.setParent(parent, false);
    GameObject padLamp = mesh(scene, builtin::kSphereMesh, builtin::kDefaultMaterial, "Pad Lamp",
                              frame.at(5.6f, 2.6f, kRow - 1.6f), glm::vec3(0.6f), parent);
    padLamp.addComponent<LightComponent>(
        LightComponent{.type = LightType::Point, .color = {0.3f, 1.0f, 0.4f}, .intensity = 10.0f, .range = 8.0f});
    padLamp.setActive(false);
    piece(frame, scene, ShapeKind::Pillar, "Pad Lamp Post", {5.6f, 0.12f, kRow - 1.6f}, {0.4f, 2.3f, 0.4f},
          builtin::kMetalMaterial, parent);
    plaque(frame, builder, parent, "Pad.rmgraph",
           "Trigger Enter and Trigger Exit events switch the green lamp on and off. Step on the pad.", 5.6f, kRow + 2.0f);
}

// A crystal on a pedestal: use it three times and the star appears.
void buildButton(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject pedestal = piece(frame, scene, ShapeKind::Pillar, "Crystal Button", {0.0f, 0.12f, -3.0f},
                                {0.9f, 1.2f, 0.9f}, builtin::kConcreteMaterial, parent);
    interactable(pedestal, "Press the crystal", 3.5f);
    script(pedestal, "SecretButton.rmgraph", {{"needed", 3.0}});
    GameObject crystal = model(scene, builder.assets.crystal, "Button Crystal", frame.at(0.0f, 1.9f, -3.0f), 0.8f, parent);
    script(crystal, "Spinner.lua", {{"speed", 60.0}});
    plaque(frame, builder, parent, "SecretButton.rmgraph",
           "A graph with a variable: each press counts one, and the third reveals the star.", 2.2f, -3.0f);
    star(builder, "Visual", frame.at(0.0f, 2.2f, -6.2f), false, parent);
}

} // namespace

void buildVisualLab(Builder& builder)
{
    const Frame frame = Frame::facingHub(kVisualLab);
    GameObject root = folder(builder.scene, "Visual Lab");
    GameObject floor = piece(frame, builder.scene, ShapeKind::Box, "Lab Floor", {0.0f, 0.0f, 0.0f}, {17.0f, 0.12f, 17.0f},
                             builtin::kConcreteMaterial, root);
    surfaces(floor, builder.assets.neonGrid, builtin::kConcreteMaterial);
    floor.getComponent<SurfaceMaterialsComponent>().metresPerTextureRepeat = 4.0f;
    GameObject wall = piece(frame, builder.scene, ShapeKind::Wall, "Lab Wall", {0.0f, 0.0f, -8.5f}, {17.3f, 3.6f, 0.3f},
                            builtin::kConcreteMaterial, root);
    wall.getComponent<ShapeComponent>().opening = OpeningKind::None;
    surfaces(wall, builder.assets.neonGrid, builder.assets.neonGrid);
    sign(builder, "VISUAL LAB", frame.at(-5.0f, 0.0f, 9.5f), frame.yaw(), root);

    buildExhibits(frame, builder, root);
    buildButton(frame, builder, root);
}

} // namespace rm::showcase
