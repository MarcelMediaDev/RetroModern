// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseLights.cpp
//  Description: The Light Court of the Showcase project (Phase 2, rendering): a roofed room that is dark until the
//               player turns the three coloured lamps on, a spot light that casts a shadow, and the retro look of
//               textures on spinning objects. Switching all three lamps on makes the star appear.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

constexpr float kHalf = 6.0f;   // half the width of the room
constexpr float kHeight = 4.4f; // the walls

void buildRoom(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject floor = piece(frame, scene, ShapeKind::Box, "Court Floor", {0.0f, 0.0f, 0.0f},
                             {2 * kHalf, 0.12f, 2 * kHalf}, builtin::kConcreteMaterial, parent);
    surfaces(floor, builder.assets.checker, builtin::kConcreteMaterial);
    floor.getComponent<SurfaceMaterialsComponent>().metresPerTextureRepeat = 3.0f;

    const struct
    {
        const char* name;
        glm::vec3 at;
        float yaw;
        OpeningKind opening;
    } walls[] = {
        {"Court Wall Back", {0.0f, 0.0f, -kHalf}, 0.0f, OpeningKind::None},
        {"Court Wall Left", {-kHalf, 0.0f, 0.0f}, 90.0f, OpeningKind::None},
        {"Court Wall Right", {kHalf, 0.0f, 0.0f}, 90.0f, OpeningKind::None},
        {"Court Wall Front", {0.0f, 0.0f, kHalf}, 0.0f, OpeningKind::Door},
    };
    for (const auto& wall : walls)
    {
        GameObject object = piece(frame, scene, ShapeKind::Wall, wall.name, wall.at, {2 * kHalf + 0.3f, kHeight, 0.3f},
                                  builtin::kBrickMaterial, parent, wall.yaw);
        auto& params = object.getComponent<ShapeComponent>();
        params.opening = wall.opening;
        params.openingWidth = 2.6f;
        params.openingHeight = 2.9f;
    }
    GameObject roof = piece(frame, scene, ShapeKind::Box, "Court Roof", {0.0f, kHeight, 0.0f},
                            {2 * kHalf + 1.0f, 0.3f, 2 * kHalf + 1.0f}, builtin::kRoofTilesMaterial, parent);
    exhibit(roof, "Light Court",
            "Inside it is dark. Point lights, spot lights and the sun are all drawn per pixel with a limit of 16 lights.",
            "Inspect", 8.0f);
    sign(builder, "LIGHT COURT", frame.at(-4.8f, 0.0f, kHalf + 3.5f), frame.yaw(), parent);
}

// A lamp on a post, and the switch that turns it on.
void buildLamp(const Frame& frame, Builder& builder, const GameObject& parent, const char* colourName,
               const glm::vec3& colour, float x, float z)
{
    Scene& scene = builder.scene;
    const std::string name = std::string("Light ") + colourName;
    piece(frame, scene, ShapeKind::Pillar, name + " Post", {x, 0.0f, z}, {0.5f, 2.2f, 0.5f}, builtin::kMetalMaterial,
          parent);
    GameObject lamp = light(scene, LightType::Point, name, frame.at(x, 2.7f, z), colour, 14.0f, 9.0f, parent);
    lamp.setActive(false);
    mesh(scene, builtin::kSphereMesh, builtin::kDefaultMaterial, name + " Bulb", frame.at(x, 2.5f, z),
         glm::vec3(0.45f), parent);

    const float switchX = x * 0.75f;
    const float switchZ = z + 1.6f;
    piece(frame, scene, ShapeKind::Pillar, name + " Switch Post", {switchX, 0.0f, switchZ}, {0.3f, 0.8f, 0.3f},
          builtin::kConcreteMaterial, parent);
    GameObject button = cube(frame, scene, name + " Switch", {switchX, 1.0f, switchZ}, {0.4f, 0.3f, 0.4f},
                             builtin::kMetalMaterial, parent);
    interactable(button, std::string("Turn on the ") + colourName + " light", 3.5f);
    box(button, glm::vec3(1.0f));
    script(button, "ColorSwitch.lua",
           {{"target", name},
            {"onMaterial", builder.assets.gold.toString()},
            {"offMaterial", builtin::kMetalMaterial.toString()},
            {"sound", builder.assets.click.toString()}});
}

} // namespace

void buildLightCourt(Builder& builder)
{
    const Frame frame = Frame::facingHub(kLightCourt);
    Scene& scene = builder.scene;
    GameObject root = folder(scene, "Light Court");
    buildRoom(frame, builder, root);

    // A dim light so that the room is not pitch black, and the three coloured ones, off to begin with.
    light(scene, LightType::Point, "Court Ambient", frame.at(0.0f, 3.8f, 0.0f), {1.0f, 0.95f, 0.85f}, 1.0f, 12.0f, root);
    buildLamp(frame, builder, root, "Red", {1.0f, 0.15f, 0.1f}, -4.2f, -3.6f);
    buildLamp(frame, builder, root, "Green", {0.15f, 1.0f, 0.2f}, 0.0f, -4.6f);
    buildLamp(frame, builder, root, "Blue", {0.2f, 0.35f, 1.0f}, 4.2f, -3.6f);

    // The showpiece: a checkered cube that turns under a spot light, casting a shadow on the floor.
    GameObject pedestal = piece(frame, scene, ShapeKind::Cylinder, "Showpiece Pedestal", {0.0f, 0.12f, 0.5f},
                                {1.6f, 0.7f, 1.6f}, builtin::kConcreteMaterial, root);
    exhibit(pedestal, "Spot light and shadows",
            "A spot light with a cone and a shadow. Textures are sampled without smoothing, so the cube stays pixelated.",
            "Inspect", 6.0f);
    GameObject cubeObject = block(scene, "Spinning Cube", frame.at(0.0f, 1.45f, 0.5f), glm::vec3(0.9f),
                                  builder.assets.checker, root);
    script(cubeObject, "Spinner.lua", {{"speed", 50.0}, {"bob", 0.1}});
    GameObject spot = light(scene, LightType::Spot, "Showpiece Spot", frame.at(0.0f, 3.9f, 0.5f), {1.0f, 0.95f, 0.8f}, 40.0f,
                            9.0f, root);
    spot.getTransform().rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    auto& spotLight = spot.getComponent<LightComponent>();
    spotLight.castsShadows = true;
    spotLight.innerConeAngle = 0.3f;
    spotLight.outerConeAngle = 0.55f;

    // The puzzle: all three on shows the star above the pedestal.
    GameObject puzzle = scene.createGameObject("Light Puzzle");
    puzzle.getTransform().position = frame.at(0.0f, 0.0f, 0.0f);
    script(puzzle, "LightPuzzle.lua");
    puzzle.setParent(root, false);
    star(builder, "Light", frame.at(0.0f, 2.3f, -1.5f), false, root);
}

} // namespace rm::showcase
