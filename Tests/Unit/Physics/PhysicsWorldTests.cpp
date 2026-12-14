// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Physics/PhysicsWorldTests.cpp
//  Description: Unit tests for the physics world: moving bodies fall onto shapes and terrain and come to rest there,
//               balls roll, Mesh colliders follow their model's meshes, and triggers, events and raycasts.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <cmath>
#include <optional>
#include <vector>

TEST_CASE("A visual scene can gain and lose physics objects between ticks", "[physics]")
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    rm::PhysicsWorld physics;
    auto prop = scene.createGameObject("Prop");
    prop.addComponent<rm::MeshRendererComponent>();
    const auto tick = [&] { physics.step(scene, geometry, library, terrains, resources, 1.0f / 60.0f); };
    tick();
    CHECK(physics.bodyCount() == 0);
    prop.addComponent<rm::ColliderComponent>();
    tick();
    CHECK(physics.bodyCount() == 1);
    prop.removeComponent<rm::ColliderComponent>();
    tick();
    CHECK(physics.bodyCount() == 0);
    prop.addComponent<rm::CharacterControllerComponent>();
    tick();
    REQUIRE(physics.characterState(prop.guid()).has_value());
    prop.removeComponent<rm::CharacterControllerComponent>();
    tick();
    CHECK_FALSE(physics.characterState(prop.guid()).has_value());
    CHECK(physics.events().empty());
}

TEST_CASE("A moving body falls onto what is below it and comes to rest on top", "[physics]")
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    float groundTop = 0.0f;

    SECTION("a shape")
    {
        rm::GameObject platform = scene.createGameObject("Platform");
        platform.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 8.0f}});
        groundTop = 0.5f;
    }
    SECTION("a terrain")
    {
        const rm::Guid id = rm::Guid::generate();
        terrains.set(id, rm::geometry::makeFlatHeightfield(16, 1.0f, 2.0f));
        scene.createGameObject("Terrain").addComponent<rm::TerrainComponent>(rm::TerrainComponent{id});
        groundTop = 2.0f;
    }

    rm::GameObject crate = scene.createGameObject("Crate");
    crate.getTransform().position = {0.0f, 4.0f, 0.0f};
    crate.addComponent<rm::ColliderComponent>();
    crate.addComponent<rm::RigidBodyComponent>();

    rm::PhysicsWorld physics;
    for (int step = 0; step < 180; ++step)
    {
        physics.step(scene, geometry, library, terrains, resources, 1.0f / 60.0f);
    }
    CHECK(physics.bodyCount() == 2);
    // Jolt lets resting bodies sink up to 2 cm into what they rest on.
    CHECK(crate.getTransform().position.y == Catch::Approx(groundTop + 0.5f).margin(0.025f));
}

TEST_CASE("A moving ball keeps its speed as it rolls down a slope", "[physics]")
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    rm::GameObject slope = scene.createGameObject("Slope");
    slope.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {4.0f, 0.5f, 20.0f}});
    slope.getTransform().rotation = glm::angleAxis(glm::radians(-15.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    rm::GameObject ball = scene.createGameObject("Ball");
    ball.getTransform().position = {0.0f, 1.0f, 0.0f};
    ball.addComponent<rm::ShapeComponent>(rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Sphere});
    ball.addComponent<rm::RigidBodyComponent>();

    rm::PhysicsWorld physics;
    for (int step = 0; step < 120; ++step)
    {
        physics.step(scene, geometry, library, terrains, resources, 1.0f / 60.0f);
    }
    // A ball rolling without slipping on 15 degrees covers about 3.6 m in 2 s.
    CHECK(ball.getTransform().position.z < -3.0f);
}

TEST_CASE("A still Mesh collider collides as the exact meshes of its model", "[physics]")
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    // Two pillars in one mesh with a 2 m gap between them, which a convex hull would fill.
    rm::MeshData pillars = rm::primitives::cube();
    const std::size_t corners = pillars.vertices.size();
    pillars.vertices.insert(pillars.vertices.end(), pillars.vertices.begin(), pillars.vertices.end());
    for (std::size_t index = 0; index < pillars.vertices.size(); ++index)
    {
        pillars.vertices[index].position.x += index < corners ? -1.5f : 1.5f;
    }
    const std::size_t indices = pillars.indices.size();
    for (std::size_t index = 0; index < indices; ++index)
    {
        pillars.indices.push_back(pillars.indices[index] + static_cast<uint32_t>(corners));
    }
    const rm::Guid mesh = rm::Guid::generate();
    REQUIRE(resources.addMesh(mesh, rm::MeshHandle{.index = 0}, pillars).has_value());

    rm::GameObject model = scene.createGameObject("Model");
    model.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.shape = rm::ColliderShape::Mesh});
    rm::GameObject part = scene.createGameObject("Part");
    REQUIRE(part.setParent(model));
    part.addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = mesh});
    rm::GameObject crate = scene.createGameObject("Crate");
    crate.getTransform().position = {0.0f, 3.0f, 0.0f};
    crate.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.size = glm::vec3(0.5f)});
    crate.addComponent<rm::RigidBodyComponent>();

    rm::PhysicsWorld physics;
    for (int step = 0; step < 90; ++step)
    {
        physics.step(scene, geometry, library, terrains, resources, 1.0f / 60.0f);
    }
    CHECK(physics.bodyCount() == 2);
    CHECK(crate.getTransform().position.y < -1.0f);
}

namespace
{

// Steps for `seconds` and returns every event of the steps.
std::vector<rm::PhysicsEvent> runFor(rm::PhysicsWorld& physics, rm::Scene& scene, float seconds)
{
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    std::vector<rm::PhysicsEvent> events;
    for (int step = 0; step < static_cast<int>(seconds * 60.0f); ++step)
    {
        physics.step(scene, geometry, library, terrains, resources, 1.0f / 60.0f);
        events.insert(events.end(), physics.events().begin(), physics.events().end());
    }
    return events;
}

rm::GameObject makeGround(rm::Scene& scene)
{
    rm::GameObject ground = scene.createGameObject("Ground");
    ground.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 8.0f}});
    return ground;
}

rm::GameObject makeCrate(rm::Scene& scene, float height)
{
    rm::GameObject crate = scene.createGameObject("Crate");
    crate.getTransform().position = {0.0f, height, 0.0f};
    crate.addComponent<rm::ColliderComponent>();
    crate.addComponent<rm::RigidBodyComponent>();
    return crate;
}

} // namespace

TEST_CASE("A trigger reports a body that falls through it and blocks nothing", "[physics]")
{
    rm::Scene scene;
    makeGround(scene);
    rm::GameObject zone = scene.createGameObject("Zone");
    zone.getTransform().position = {0.0f, 3.0f, 0.0f};
    zone.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.size = {4.0f, 2.0f, 4.0f}, .isTrigger = true});
    rm::GameObject crate = makeCrate(scene, 8.0f);

    rm::PhysicsWorld physics;
    std::vector<rm::PhysicsEvent> triggers;
    for (const rm::PhysicsEvent& event : runFor(physics, scene, 3.0f))
    {
        if (event.type == rm::PhysicsEventType::TriggerEnter || event.type == rm::PhysicsEventType::TriggerExit)
        {
            triggers.push_back(event);
        }
    }
    REQUIRE(triggers.size() == 2);
    CHECK(triggers[0].type == rm::PhysicsEventType::TriggerEnter);
    CHECK(triggers[0].first == zone.guid());
    CHECK(triggers[0].second == crate.guid());
    CHECK(triggers[1].type == rm::PhysicsEventType::TriggerExit);
    CHECK(crate.getTransform().position.y == Catch::Approx(1.0f).margin(0.025f));
}

TEST_CASE("A crate that lands and settles gives one collision enter and no exit", "[physics]")
{
    rm::Scene scene;
    rm::GameObject ground = makeGround(scene);
    rm::GameObject crate = makeCrate(scene, 3.0f);

    rm::PhysicsWorld physics;
    int enters = 0;
    int exits = 0;
    for (const rm::PhysicsEvent& event : runFor(physics, scene, 6.0f))
    {
        enters += event.type == rm::PhysicsEventType::CollisionEnter ? 1 : 0;
        exits += event.type == rm::PhysicsEventType::CollisionExit ? 1 : 0;
        CHECK(((event.first == ground.guid() && event.second == crate.guid()) ||
               (event.first == crate.guid() && event.second == ground.guid())));
    }
    CHECK(enters == 1);
    CHECK(exits == 0);
}

TEST_CASE("Rays and sphere casts find the nearest solid and skip triggers and ignored objects", "[physics]")
{
    rm::Scene scene;
    rm::GameObject ground = makeGround(scene);
    rm::GameObject zone = scene.createGameObject("Zone");
    zone.getTransform().position = {0.0f, 2.0f, 0.0f};
    zone.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.isTrigger = true});

    rm::PhysicsWorld physics;
    runFor(physics, scene, 0.1f);

    const std::optional<rm::RayHit> ray = physics.raycast({0.0f, 5.0f, 0.0f}, {0.0f, -2.0f, 0.0f}, 10.0f);
    REQUIRE(ray.has_value());
    CHECK(ray->object == ground.guid());
    CHECK(ray->distance == Catch::Approx(4.5f));
    CHECK(ray->point.y == Catch::Approx(0.5f));
    CHECK(ray->normal.y == Catch::Approx(1.0f));
    CHECK_FALSE(physics.raycast({0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 3.0f).has_value());
    CHECK_FALSE(physics.raycast({0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 10.0f, ground.guid()).has_value());

    const std::optional<rm::RayHit> sphere = physics.sphereCast({0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 0.5f, 10.0f);
    REQUIRE(sphere.has_value());
    CHECK(sphere->object == ground.guid());
    CHECK(sphere->distance == Catch::Approx(4.0f).margin(0.01f));
    CHECK(sphere->normal.y == Catch::Approx(1.0f).margin(0.01f));
}

TEST_CASE("A character stands on the ground, walks, stops at walls, climbs low steps and jumps", "[physics]")
{
    rm::Scene scene;
    makeGround(scene);
    rm::GameObject player = scene.createGameObject("Player");
    player.getTransform().position = {0.0f, 0.5f, 0.0f};
    player.addComponent<rm::CharacterControllerComponent>();
    const auto obstacle = [&scene](float height)
    {
        rm::GameObject box = scene.createGameObject("Obstacle");
        box.getTransform().position = {0.0f, 0.5f, -3.0f};
        box.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {4.0f, height, 1.0f}});
    };

    rm::PhysicsWorld physics;
    runFor(physics, scene, 0.5f);
    REQUIRE(physics.characterState(player.guid()).has_value());
    CHECK(physics.characterState(player.guid())->onGround);
    CHECK(player.getTransform().position.y == Catch::Approx(0.5f).margin(0.05f));

    SECTION("it walks where it is told and stays where it stops")
    {
        physics.setCharacterInput(player.guid(), {0.0f, 0.0f, -2.0f});
        runFor(physics, scene, 1.0f);
        CHECK(player.getTransform().position.z == Catch::Approx(-2.0f).margin(0.1f));
        physics.setCharacterInput(player.guid(), {0.0f, 0.0f, 0.0f});
        runFor(physics, scene, 0.5f);
        const float stopped = player.getTransform().position.z;
        runFor(physics, scene, 0.5f);
        CHECK(player.getTransform().position.z == Catch::Approx(stopped).margin(0.001f));
    }
    SECTION("it stops at a wall")
    {
        obstacle(2.0f);
        physics.setCharacterInput(player.guid(), {0.0f, 0.0f, -2.0f});
        runFor(physics, scene, 3.0f);
        CHECK(player.getTransform().position.z == Catch::Approx(-2.1f).margin(0.1f));
        CHECK(player.getTransform().position.y == Catch::Approx(0.5f).margin(0.05f));
    }
    SECTION("it climbs a step lower than its step height")
    {
        obstacle(0.3f);
        physics.setCharacterInput(player.guid(), {0.0f, 0.0f, -2.0f});
        runFor(physics, scene, 1.6f);
        CHECK(player.getTransform().position.z < -2.8f);
        CHECK(player.getTransform().position.y == Catch::Approx(0.8f).margin(0.05f));
    }
    SECTION("it jumps and lands again")
    {
        physics.setCharacterInput(player.guid(), {0.0f, 0.0f, 0.0f}, 4.0f);
        runFor(physics, scene, 0.3f);
        CHECK(player.getTransform().position.y > 0.8f);
        CHECK_FALSE(physics.characterState(player.guid())->onGround);
        runFor(physics, scene, 2.0f);
        CHECK(physics.characterState(player.guid())->onGround);
        CHECK(player.getTransform().position.y == Catch::Approx(0.5f).margin(0.05f));
    }
}

TEST_CASE("A character stands on a gentle slope but slides down a steep one", "[physics]")
{
    rm::Scene scene;
    rm::GameObject slope = makeGround(scene);
    rm::GameObject player = scene.createGameObject("Player");
    player.addComponent<rm::CharacterControllerComponent>();

    float degrees = 0.0f;
    SECTION("30 degrees")
    {
        degrees = 30.0f;
    }
    SECTION("70 degrees")
    {
        degrees = 70.0f;
    }
    const float radians = glm::radians(degrees);
    slope.getTransform().rotation = glm::angleAxis(radians, glm::vec3(1.0f, 0.0f, 0.0f));
    player.getTransform().position = {0.0f, 0.5f * std::cos(radians) + 0.1f, 0.5f * std::sin(radians)};

    rm::PhysicsWorld physics;
    const float start = player.getTransform().position.z;
    runFor(physics, scene, 1.0f);
    const float landed = player.getTransform().position.z;
    runFor(physics, scene, 2.0f);
    if (degrees < 45.0f)
    {
        CHECK(physics.characterState(player.guid())->onGround);
        CHECK(player.getTransform().position.z == Catch::Approx(landed).margin(0.05f));
    }
    else
    {
        CHECK_FALSE(physics.characterState(player.guid())->onGround);
        CHECK(player.getTransform().position.z > start + 1.0f);
    }
}

TEST_CASE("A character enters and leaves a trigger and pushes a crate", "[physics]")
{
    rm::Scene scene;
    makeGround(scene);
    rm::GameObject player = scene.createGameObject("Player");
    player.getTransform().position = {0.0f, 0.5f, 2.0f};
    player.addComponent<rm::CharacterControllerComponent>();
    rm::GameObject zone = scene.createGameObject("Zone");
    zone.getTransform().position = {0.0f, 0.5f, 0.0f};
    zone.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.size = {2.0f, 2.0f, 2.0f}, .isTrigger = true});
    // Higher than a step, so it is pushed rather than walked over.
    rm::GameObject crate = makeCrate(scene, 1.01f);
    crate.getTransform().position.z = -2.5f;

    rm::PhysicsWorld physics;
    runFor(physics, scene, 0.2f);
    physics.setCharacterInput(player.guid(), {0.0f, 0.0f, -2.0f});
    std::vector<rm::PhysicsEvent> triggers;
    for (const rm::PhysicsEvent& event : runFor(physics, scene, 3.0f))
    {
        if (event.type == rm::PhysicsEventType::TriggerEnter || event.type == rm::PhysicsEventType::TriggerExit)
        {
            triggers.push_back(event);
        }
    }
    REQUIRE(triggers.size() == 2);
    CHECK(triggers[0].type == rm::PhysicsEventType::TriggerEnter);
    CHECK(triggers[0].first == zone.guid());
    CHECK(triggers[0].second == player.guid());
    CHECK(triggers[1].type == rm::PhysicsEventType::TriggerExit);
    CHECK(crate.getTransform().position.z < -3.0f);
}
