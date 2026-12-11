// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Gameplay/PlayerControllersTests.cpp
//  Description: Unit tests for the player controllers: walking and looking in first person, jumping, and the third
//               person camera and body.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>

namespace
{

constexpr float kStep = 1.0f / 60.0f;

// A wide floor with the player standing on it at the origin, facing -Z, and a camera at its eyes.
struct Stage
{
    rm::Scene scene;
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    rm::PhysicsWorld physics;
    rm::GameObject player;
    rm::GameObject camera;

    explicit Stage(rm::PlayerView view)
    {
        rm::GameObject ground = scene.createGameObject("Ground");
        ground.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {40.0f, 0.5f, 40.0f}});
        player = scene.createGameObject("Player");
        player.getTransform().position = {0.0f, 0.5f, 0.0f};
        player.addComponent<rm::CharacterControllerComponent>();
        player.addComponent<rm::PlayerControllerComponent>(rm::PlayerControllerComponent{.view = view});
        camera = scene.createGameObject("Camera");
        camera.addComponent<rm::CameraComponent>();
        camera.setParent(player, false);
        camera.getTransform().position = {0.0f, 1.6f, 0.0f};
    }

    void run(float seconds, const rm::PlayerInput& input = {})
    {
        for (long frame = 0; frame < std::lround(seconds / kStep); ++frame)
        {
            rm::updatePlayerControllers(scene, physics, input, kStep);
            physics.step(scene, geometry, library, terrains, resources, kStep);
        }
    }

    glm::vec3 position() const { return player.getTransform().position; }
    // Where an object looks, in the world.
    glm::vec3 forwardOf(rm::GameObject object)
    {
        scene.updateWorldTransforms();
        return -glm::vec3(object.getComponent<rm::WorldTransformComponent>().matrix[2]);
    }
    glm::vec3 worldPositionOf(rm::GameObject object)
    {
        scene.updateWorldTransforms();
        return glm::vec3(object.getComponent<rm::WorldTransformComponent>().matrix[3]);
    }
};

} // namespace

TEST_CASE("A first person player walks where it looks and pitches its camera", "[gameplay]")
{
    Stage stage(rm::PlayerView::FirstPerson);
    stage.run(0.5f);
    REQUIRE(stage.physics.characterState(stage.player.guid()).has_value());

    SECTION("it walks forward, which is -Z until it turns")
    {
        stage.run(1.0f, {.move = {0.0f, 1.0f}});
        CHECK(stage.position().z == Catch::Approx(-4.0f).margin(0.2f));
        CHECK(stage.position().x == Catch::Approx(0.0f).margin(0.01f));
        stage.run(1.0f, {.move = {0.0f, 1.0f}, .sprint = true});
        CHECK(stage.position().z == Catch::Approx(-11.0f).margin(0.3f));
    }
    SECTION("turning right makes forward point to +X, and sideways steps follow")
    {
        stage.run(kStep, {.look = {600.0f, 0.0f}}); // 90 degrees at 0.15 degrees a pixel
        CHECK(stage.forwardOf(stage.player).x == Catch::Approx(1.0f).margin(0.01f));
        CHECK(stage.forwardOf(stage.camera).x == Catch::Approx(1.0f).margin(0.01f));
        stage.run(1.0f, {.move = {0.0f, 1.0f}});
        CHECK(stage.position().x == Catch::Approx(4.0f).margin(0.2f));
        stage.run(1.0f, {.move = {1.0f, 0.0f}});
        CHECK(stage.position().z == Catch::Approx(4.0f).margin(0.2f));
    }
    SECTION("looking up tilts the camera and stops at the limit")
    {
        stage.run(kStep, {.look = {0.0f, -200.0f}}); // 30 degrees up
        CHECK(stage.forwardOf(stage.camera).y == Catch::Approx(0.5f).margin(0.01f));
        CHECK(stage.forwardOf(stage.player).y == Catch::Approx(0.0f).margin(0.001f));
        stage.run(kStep, {.look = {0.0f, -100000.0f}});
        CHECK(stage.forwardOf(stage.camera).y == Catch::Approx(0.9848f).margin(0.01f)); // 80 degrees
    }
    SECTION("a jump reaches about the jump height")
    {
        float top = 0.0f;
        stage.run(kStep, {.jump = true});
        for (int frame = 0; frame < 90; ++frame)
        {
            stage.run(kStep);
            top = std::max(top, stage.position().y);
        }
        CHECK(top - 0.5f == Catch::Approx(1.0f).margin(0.1f));
        stage.run(1.5f);
        CHECK(stage.position().y == Catch::Approx(0.5f).margin(0.05f));
    }
}

TEST_CASE("A third person player turns to face where it walks and its camera keeps behind it", "[gameplay]")
{
    Stage stage(rm::PlayerView::ThirdPerson);
    stage.run(0.5f);

    SECTION("the camera is behind and above, looking at the player")
    {
        const glm::vec3 offset = stage.worldPositionOf(stage.camera) - stage.worldPositionOf(stage.player);
        CHECK(offset.z == Catch::Approx(4.0f).margin(0.05f));
        CHECK(offset.y == Catch::Approx(1.6f).margin(0.05f));
        CHECK(stage.forwardOf(stage.camera).z == Catch::Approx(-1.0f).margin(0.01f));
    }
    SECTION("the body turns to face sideways steps while the camera stays")
    {
        stage.run(1.0f, {.move = {1.0f, 0.0f}});
        CHECK(stage.forwardOf(stage.player).x == Catch::Approx(1.0f).margin(0.01f));
        CHECK(stage.forwardOf(stage.camera).z == Catch::Approx(-1.0f).margin(0.01f));
        CHECK(stage.position().x == Catch::Approx(4.0f).margin(0.2f));
    }
    SECTION("a wall behind brings the camera closer")
    {
        rm::GameObject wall = stage.scene.createGameObject("Wall");
        wall.getTransform().position = {0.0f, 0.0f, 2.5f};
        wall.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {4.0f, 3.0f, 1.0f}});
        stage.run(0.5f);
        const glm::vec3 offset = stage.worldPositionOf(stage.camera) - stage.worldPositionOf(stage.player);
        CHECK(offset.z > 1.0f);
        CHECK(offset.z < 2.0f);
    }
}
