// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Physics/PhysicsWorldTests.cpp
//  Description: Unit tests for the physics world: moving bodies fall onto shapes and terrain and come to rest there,
//               and balls roll.
// =====================================================================================================================

#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

TEST_CASE("A moving body falls onto what is below it and comes to rest on top", "[physics]")
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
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
        physics.step(scene, geometry, library, terrains, 1.0f / 60.0f);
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
        physics.step(scene, geometry, library, terrains, 1.0f / 60.0f);
    }
    // A ball rolling without slipping on 15 degrees covers about 3.6 m in 2 s.
    CHECK(ball.getTransform().position.z < -3.0f);
}
