// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseWorld.cpp
//  Description: The land of the Showcase project: sky and fog, the terrain with its hills and pond, the hub with its
//               monument and signposts, the roads, fences, walls and hedges, and the trees.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

#include "Engine/Geometry/Heightfield.h"
#include "Engine/Scene/SceneEnvironment.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace rm::showcase
{

namespace
{

using namespace kit;

constexpr uint32_t kTerrainCells = 128;
constexpr float kPlateauRadius = 46.0f;
constexpr glm::vec2 kPond{-16.0f, 39.0f};
constexpr float kPondRadius = 9.0f;

float smoothStep(float low, float high, float value)
{
    const float t = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float groundHeight(float x, float z)
{
    const float radius = std::hypot(x, z);
    const float rise = std::min((radius - kPlateauRadius) / 18.0f, 1.6f);
    float height = 0.0f;
    if (rise > 0.0f)
    {
        height = 18.0f * rise * rise * (0.8f + 0.35f * std::sin(x * 0.21f + 1.0f) * std::cos(z * 0.17f));
    }
    const float pond = std::hypot(x - kPond.x, z - kPond.y);
    if (pond < kPondRadius)
    {
        height -= 1.5f * smoothStep(0.0f, 1.0f, 1.0f - pond / kPondRadius);
    }
    return height;
}

geometry::Heightfield makeLand()
{
    geometry::Heightfield field = geometry::makeFlatHeightfield(kTerrainCells, 1.0f);
    const float half = field.sizeMetres() * 0.5f;
    for (uint32_t z = 0; z < field.points(); ++z)
    {
        for (uint32_t x = 0; x < field.points(); ++x)
        {
            field.height(x, z) = groundHeight(static_cast<float>(x) - half, static_cast<float>(z) - half);
        }
    }
    // Layers: grass 0, dirt 1, rock 2, sand 3.
    for (uint32_t z = 0; z < field.cells; ++z)
    {
        for (uint32_t x = 0; x < field.cells; ++x)
        {
            const float worldX = static_cast<float>(x) - half + 0.5f;
            const float worldZ = static_cast<float>(z) - half + 0.5f;
            const float radius = std::hypot(worldX, worldZ);
            const float pond = std::hypot(worldX - kPond.x, worldZ - kPond.y);
            uint8_t layer = 0;
            if (pond < kPondRadius + 2.5f)
            {
                layer = 3;
            }
            else if (groundHeight(worldX, worldZ) > 11.0f)
            {
                layer = 2;
            }
            else if (radius > kPlateauRadius - 3.0f && radius < kPlateauRadius + 4.0f)
            {
                layer = 1;
            }
            field.layers[static_cast<std::size_t>(z) * field.cells + x] = layer;
        }
    }
    return field;
}

GameObject path(Scene& scene, PathProfile profile, const std::string& name, const std::vector<glm::vec3>& points,
                bool closed, const GameObject& parent, float width = -1.0f, float height = -1.0f)
{
    GameObject object = editor::createPathObject(scene, profile, {0.0f, 0.0f, 0.0f});
    object.setName(name);
    auto& params = object.getComponent<PathComponent>();
    params.closed = closed;
    params.followGround = true;
    if (width > 0.0f)
    {
        params.width = width;
    }
    if (height > 0.0f)
    {
        params.height = height;
    }
    int number = 1;
    for (const glm::vec3& point : points)
    {
        GameObject control = scene.createGameObject("Point " + std::to_string(number++));
        control.setParent(object, false);
        control.getTransform().position = point;
    }
    GameObject owner = parent;
    parentTo(object, owner);
    return object;
}

glm::vec3 polar(float radius, float degrees)
{
    const float angle = glm::radians(degrees);
    return {std::cos(angle) * radius, 0.0f, std::sin(angle) * radius};
}

// The six pavilions, in the order of the roads and signposts.
struct Pavilion
{
    const char* sign;
    glm::vec3 centre;
};

const std::vector<Pavilion>& pavilions()
{
    static const std::vector<Pavilion> list{{"SHAPE GALLERY", kShapeGallery}, {"LIGHT COURT", kLightCourt},
                                            {"PHYSICS YARD", kPhysicsYard},   {"AUDIO GARDEN", kAudioGarden},
                                            {"LUA LAB", kScriptLab},          {"VISUAL LAB", kVisualLab}};
    return list;
}

void buildRoads(Scene& scene, const GameObject& parent)
{
    for (const Pavilion& pavilion : pavilions())
    {
        const glm::vec3 direction = glm::normalize(pavilion.centre);
        const glm::vec3 across(-direction.z, 0.0f, direction.x);
        std::vector<glm::vec3> points{direction * 11.0f, direction * 17.0f + across * 1.5f,
                                      direction * (glm::length(pavilion.centre) - 15.0f) - across * 1.5f,
                                      direction * (glm::length(pavilion.centre) - 9.0f)};
        path(scene, PathProfile::Road, std::string("Road to ") + pavilion.sign, points, false, parent, 4.0f);
    }
}

void buildBoundaries(Scene& scene, const GameObject& parent)
{
    // The fence at the edge of the flat land.
    std::vector<glm::vec3> ring;
    for (int index = 0; index < 28; ++index)
    {
        ring.push_back(polar(kPlateauRadius - 3.5f, 360.0f * static_cast<float>(index) / 28.0f));
    }
    path(scene, PathProfile::Fence, "Boundary Fence", ring, true, parent, -1.0f, 1.4f);

    // Hedges (low rock boundaries) between the roads around the hub.
    for (int index = 0; index < 6; ++index)
    {
        const float centre = 30.0f + 60.0f * static_cast<float>(index);
        std::vector<glm::vec3> arc;
        for (int step = 0; step <= 4; ++step)
        {
            arc.push_back(polar(13.5f, centre - 17.0f + 8.5f * static_cast<float>(step)));
        }
        path(scene, PathProfile::Boundary, "Hedge", arc, false, parent, 0.8f, 0.9f);
    }

    // An old wall that runs along the north-west edge, with gaps.
    for (const auto& [from, to] : {std::pair{205.0f, 225.0f}, std::pair{232.0f, 250.0f}})
    {
        std::vector<glm::vec3> wall;
        for (int step = 0; step <= 4; ++step)
        {
            wall.push_back(polar(37.0f, from + (to - from) * static_cast<float>(step) / 4.0f));
        }
        path(scene, PathProfile::Wall, "Old Wall", wall, false, parent, 0.8f, 2.4f);
    }
}

void buildSignposts(Builder& builder, const GameObject& parent)
{
    for (const Pavilion& pavilion : pavilions())
    {
        const glm::vec3 direction = glm::normalize(pavilion.centre);
        const glm::vec3 towardsHub = -direction;
        const glm::vec3 position = direction * 9.2f + glm::vec3(0.0f, 0.3f, 0.0f) + glm::vec3(-direction.z, 0.0f, direction.x) * 3.4f;
        sign(builder, pavilion.sign, position, glm::degrees(std::atan2(towardsHub.x, towardsHub.z)), parent);
    }
}

void buildMonument(Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject base = shape(scene, ShapeKind::Pillar, "Monument", {0.0f, 0.3f, 0.0f}, {3.2f, 5.0f, 3.2f},
                            builtin::kBrickMaterial, parent);
    base.getComponent<ShapeComponent>().square = true;
    surfaces(base, builtin::kConcreteMaterial, builtin::kBrickMaterial);
    exhibit(base, "The Monument",
            "Collect the 7 stars. Each lights a pylon here.\nThe seventh appears when six pylons shine.", "Read", 5.0f);

    star(builder, "Final", {0.0f, 1.9f, -3.1f}, false, parent);

    GameObject crystal = model(scene, builder.assets.crystal, "Monument Crystal", {0.0f, 6.6f, 0.0f}, 1.6f, parent);
    script(crystal, "Spinner.lua", {{"speed", 40.0}, {"bob", 0.25}});

    // Six pylons around it; each takes the gold material when its star is found.
    const char* labels[6] = {"Shapes", "Light", "Physics", "Audio", "Lua", "Visual"};
    for (int index = 0; index < 6; ++index)
    {
        const glm::vec3 place = polar(4.6f, 30.0f + 60.0f * static_cast<float>(index));
        GameObject pylon = shape(scene, ShapeKind::Pillar, std::string("Pylon ") + labels[index],
                                 {place.x, 0.3f, place.z}, {0.9f, 1.8f, 0.9f}, builtin::kConcreteMaterial, parent);
        pylon.getComponent<ShapeComponent>().baseAndCap = true;
        interactable(pylon, "Look", 4.0f);
        script(pylon, "Pylon.lua",
               {{"star", std::string(labels[index])},
                {"litMaterial", builder.assets.gold.toString()},
                {"title", std::string(labels[index]) + " pylon"},
                {"body", "It lights up when you find the star of this pavilion."}});
    }
}

void buildHubFloor(Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    shape(scene, ShapeKind::Cylinder, "Hub Step", {0.0f, 0.0f, 0.0f}, {27.0f, 0.15f, 27.0f}, builtin::kRockMaterial,
          parent)
        .getComponent<ShapeComponent>()
        .segments = 40;
    GameObject floor = shape(scene, ShapeKind::Cylinder, "Hub Floor", {0.0f, 0.0f, 0.0f}, {23.0f, 0.3f, 23.0f},
                             builtin::kConcreteMaterial, parent);
    floor.getComponent<ShapeComponent>().segments = 40;
    surfaces(floor, builder.assets.checker, builtin::kConcreteMaterial);
    floor.getComponent<SurfaceMaterialsComponent>().metresPerTextureRepeat = 4.0f;

    // Benches between the roads.
    for (int index = 0; index < 6; ++index)
    {
        const glm::vec3 place = polar(9.6f, 60.0f * static_cast<float>(index));
        GameObject bench = shape(scene, ShapeKind::Box, "Bench", {place.x, 0.3f, place.z}, {1.8f, 0.5f, 0.6f},
                                 builtin::kWoodPlanksMaterial, parent);
        turn(bench, 90.0f - 60.0f * static_cast<float>(index));
    }
}

void buildTrees(Builder& builder, const GameObject& parent, const geometry::Heightfield& field)
{
    uint32_t state = 12345;
    const auto random = [&state]
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / static_cast<float>(1u << 24);
    };
    int made = 0;
    for (int attempt = 0; attempt < 400 && made < 46; ++attempt)
    {
        const float angle = random() * 360.0f;
        const float radius = 45.0f + random() * 20.0f;
        const glm::vec3 spot = polar(radius, angle);
        if (std::abs(spot.x) > 60.0f || std::abs(spot.z) > 60.0f)
        {
            continue;
        }
        const float height = geometry::sampleHeight(field, spot.x, spot.z);
        if (height > 14.0f)
        {
            continue;
        }
        GameObject tree = model(builder.scene, builder.assets.tree, "Tree", {spot.x, height - 0.1f, spot.z},
                                1.0f + random() * 1.3f, parent);
        turn(tree, random() * 360.0f);
        ++made;
    }
    // A few trees on the flat land, beside the pavilions' outer sides.
    for (int index = 0; index < 10; ++index)
    {
        const glm::vec3 spot = polar(40.5f, 18.0f + 36.0f * static_cast<float>(index));
        GameObject tree = model(builder.scene, builder.assets.tree, "Tree", spot, 1.2f + 0.12f * static_cast<float>(index % 4),
                                parent);
        turn(tree, 37.0f * static_cast<float>(index));
    }
}

} // namespace

World buildWorld(Scene& scene, geometry::TerrainLibrary& terrains, const Assets& assets)
{
    scene.environment().sky = SkySettings{.sunDirection = glm::normalize(glm::vec3(-0.5f, 0.55f, -0.4f)),
                                          .sunIntensity = 10.0f,
                                          .haze = 1.1f,
                                          .exposure = 1.0f};
    scene.environment().fog =
        FogSettings{.color = {0.5f, 0.62f, 0.82f}, .start = 55.0f, .end = 160.0f, .skyAmount = 0.3f};

    Builder builder{scene, assets};
    World world;
    world.heightfield = makeLand();

    GameObject land = folder(scene, "Land");
    GameObject terrain = editor::createTerrainObject(scene, terrains, kTerrainCells, 1.0f, {0.0f, 0.0f, 0.0f});
    terrain.setName("Terrain");
    world.terrain = terrain.getComponent<TerrainComponent>().terrain;
    terrains.set(world.terrain, world.heightfield);
    terrain.setParent(land, false);

    // The pond: a plane of water that nothing collides with, so the player can wade in.
    GameObject water = mesh(scene, builtin::kPlaneMesh, builtin::kWaterMaterial, "Pond Water",
                            {kPond.x, -0.55f, kPond.y}, {2.0f, 1.0f, 2.0f}, land);
    (void)water;

    GameObject roads = folder(scene, "Roads and Boundaries", land);
    buildRoads(scene, roads);
    buildBoundaries(scene, roads);

    GameObject hub = folder(scene, "Hub");
    buildHubFloor(builder, hub);
    buildMonument(builder, hub);
    buildSignposts(builder, hub);
    sign(builder, "RETROMODERN EXPO", {0.0f, 0.3f, 6.5f}, 0.0f, hub);
    sign(builder, "7 STARS TO FIND", {-5.5f, 0.3f, 4.0f}, 25.0f, hub, 2.4f);

    GameObject trees = folder(scene, "Trees", land);
    buildTrees(builder, trees, world.heightfield);

    buildShapeGallery(builder);
    buildLightCourt(builder);
    buildPhysicsYard(builder);
    buildAudioGarden(builder);
    buildScriptLab(builder);
    buildVisualLab(builder);
    buildPlayerAndHud(builder);
    return world;
}

} // namespace rm::showcase
