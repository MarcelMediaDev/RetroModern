// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseShapes.cpp
//  Description: The Shape Gallery of the Showcase project (Phase 3, world building): the thirteen procedural shapes on
//               display, a gateway, and a tower made of shapes to climb for the star.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

struct Specimen
{
    ShapeKind kind;
    const char* name;
    glm::vec3 size;
    const char* body;
};

// Places a shape of the gallery on a low plinth with a title and a few words about it.
GameObject display(const Frame& frame, Builder& builder, const GameObject& parent, const Specimen& specimen,
                   float x, float z, const Guid& material)
{
    Scene& scene = builder.scene;
    GameObject plinth = piece(frame, scene, ShapeKind::Cylinder, std::string(specimen.name) + " Plinth",
                              {x, 0.0f, z}, {3.2f, 0.25f, 3.2f}, builtin::kConcreteMaterial, parent);
    plinth.getComponent<ShapeComponent>().segments = 16;
    GameObject object = piece(frame, scene, specimen.kind, specimen.name, {x, 0.25f, z}, specimen.size, material, parent);
    exhibit(object, specimen.name, specimen.body, "Inspect", 6.0f);
    return object;
}

void buildSpecimens(const Frame& frame, Builder& builder, const GameObject& parent)
{
    const Guid& stone = builtin::kConcreteMaterial;
    const Specimen row1[] = {
        {ShapeKind::Box, "Box", {1.6f, 1.6f, 1.6f}, "The simplest shape. Pick a size and the sides, top and bottom get their own materials."},
        {ShapeKind::Ramp, "Ramp", {1.8f, 1.2f, 2.8f}, "A straight slope. Walk up it: the character climbs gentle slopes and slides off steep ones."},
        {ShapeKind::Plane, "Plane", {2.4f, 0.05f, 2.4f}, "A flat sheet, split into small faces so it can be bent into hills."},
        {ShapeKind::Sphere, "Sphere", {1.8f, 1.8f, 1.8f}, "A ball. With the same size on every axis it rolls perfectly once it is a physics body."},
        {ShapeKind::Cylinder, "Cylinder", {1.6f, 1.8f, 1.6f}, "A round column with any number of sides, from a hexagon to a smooth tube."},
        {ShapeKind::Wedge, "Wedge", {1.8f, 1.4f, 1.8f}, "A corner cut off diagonally: roofs, buttresses and sharp ramps."},
        {ShapeKind::Pillar, "Pillar", {0.7f, 2.4f, 0.7f}, "A column with a wider base and cap, round or square."},
    };
    float x = -9.0f;
    for (const Specimen& specimen : row1)
    {
        display(frame, builder, parent, specimen, x, 7.0f, stone);
        x += 3.0f;
    }

    GameObject curved = display(frame, builder, parent,
                                {ShapeKind::CurvedRamp, "Curved Ramp", {5.0f, 1.4f, 5.0f},
                                 "A ramp that turns a corner. Set how far it turns and how wide the lane is."},
                                -7.5f, 0.0f, stone);
    curved.getComponent<ShapeComponent>().laneWidth = 2.0f;
    GameObject stairs = display(frame, builder, parent,
                                {ShapeKind::Stairs, "Stairs", {1.6f, 1.4f, 3.0f},
                                 "Solid stairs. You choose how many steps; the character walks up them."},
                                -2.0f, 0.0f, stone);
    stairs.getComponent<ShapeComponent>().steps = 7;
    GameObject steps = display(frame, builder, parent,
                               {ShapeKind::Steps, "Steps", {1.6f, 1.4f, 3.0f},
                                "Floating slabs instead of a solid block, like a spiral staircase has."},
                               1.8f, 0.0f, stone);
    steps.getComponent<ShapeComponent>().steps = 7;
    GameObject wall = display(frame, builder, parent,
                              {ShapeKind::Wall, "Wall", {3.2f, 2.4f, 0.3f},
                               "A wall that can have a door, a window or an arch cut into it. This one has a window."},
                              5.2f, 0.0f, builtin::kBrickMaterial);
    wall.getComponent<ShapeComponent>().opening = OpeningKind::Window;
    wall.getComponent<ShapeComponent>().openingWidth = 1.2f;
    wall.getComponent<ShapeComponent>().openingHeight = 1.0f;
}

// The gateway on the road, and a sign.
void buildEntrance(const Frame& frame, Builder& builder, const GameObject& parent)
{
    GameObject arch = piece(frame, builder.scene, ShapeKind::Arch, "Gateway", {0.0f, 0.0f, 11.0f}, {5.0f, 4.2f, 0.7f},
                            builtin::kBrickMaterial, parent);
    arch.getComponent<ShapeComponent>().openingWidth = 3.0f;
    arch.getComponent<ShapeComponent>().openingHeight = 3.2f;
    exhibit(arch, "Arch", "A gateway: a wall with an arched opening. Walk through it.", "Inspect", 6.0f);
    sign(builder, "SHAPE GALLERY", frame.at(-5.0f, 0.0f, 10.0f), frame.yaw(), parent);
}

// A platform on pillars with a staircase up to it. The star waits on top.
void buildTower(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    constexpr float kTop = 4.2f;
    GameObject deck = piece(frame, scene, ShapeKind::Platform, "Tower Platform", {5.1f, kTop - 0.4f, -6.5f},
                            {9.2f, 0.4f, 5.0f}, builtin::kWoodPlanksMaterial, parent);
    deck.getComponent<ShapeComponent>().detail = 1.0f;
    exhibit(deck, "Platform", "A big slab made of many small faces. The tower is made of shapes too: stairs, pillars and this.",
            "Inspect", 7.0f);
    for (const glm::vec2 corner : {glm::vec2(0.9f, -8.5f), glm::vec2(9.3f, -8.5f), glm::vec2(0.9f, -4.5f)})
    {
        piece(frame, scene, ShapeKind::Pillar, "Tower Pillar", {corner.x, 0.0f, corner.y}, {0.8f, kTop - 0.4f, 0.8f},
              builtin::kConcreteMaterial, parent);
    }
    GameObject stairs = piece(frame, scene, ShapeKind::Stairs, "Tower Stairs", {8.5f, 0.0f, -4.0f + 4.2f},
                              {2.4f, kTop, 8.4f}, builtin::kConcreteMaterial, parent);
    stairs.getComponent<ShapeComponent>().steps = 21;
    star(builder, "Shapes", frame.at(5.1f, kTop + 1.3f, -6.5f), true, parent);
}

} // namespace

void buildShapeGallery(Builder& builder)
{
    const Frame frame = Frame::facingHub(kShapeGallery);
    GameObject root = folder(builder.scene, "Shape Gallery");
    GameObject floor = piece(frame, builder.scene, ShapeKind::Box, "Gallery Floor", {0.0f, 0.0f, 1.0f},
                             {23.0f, 0.12f, 20.0f}, builtin::kConcreteMaterial, root);
    surfaces(floor, builder.assets.neonGrid, builtin::kConcreteMaterial);
    floor.getComponent<SurfaceMaterialsComponent>().metresPerTextureRepeat = 4.0f;

    buildSpecimens(frame, builder, root);
    buildEntrance(frame, builder, root);
    buildTower(frame, builder, root);
}

} // namespace rm::showcase
