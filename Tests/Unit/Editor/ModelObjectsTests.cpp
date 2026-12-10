// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/ModelObjectsTests.cpp
//  Description: Unit tests for turning an imported model into scene objects, where dropped assets land, and the
//               draws and camera of model thumbnails.
// =====================================================================================================================

#include "Editor/Assets/Thumbnails.h"
#include "Editor/Scene/ModelObjects.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <cmath>
#include <vector>

using Catch::Approx;
namespace editor = rm::editor;

namespace
{

const rm::Guid kWheelMesh(30, 1);
const rm::Guid kBodyMesh(30, 2);
const rm::Guid kPaint(30, 3);

// Car (body mesh, painted) > Axle (no mesh) > Wheel (mesh, default material).
rm::ModelDescription carModel()
{
    rm::ModelDescription model;
    model.nodes.push_back(rm::ModelNode{.name = "Car", .mesh = kBodyMesh, .material = kPaint});
    model.nodes.push_back(rm::ModelNode{.name = "Axle", .parent = 0, .position = {0.0f, -0.5f, 0.0f}});
    model.nodes.push_back(
        rm::ModelNode{.name = "Wheel", .parent = 1, .position = {1.0f, 0.0f, 0.0f}, .mesh = kWheelMesh});
    return model;
}

} // namespace

TEST_CASE("A model becomes plain objects under a root, keeping its hierarchy", "[editor][assets]")
{
    rm::Scene scene;
    const rm::GameObject root = editor::createModelObjects(scene, carModel(), "car", {2.0f, 0.0f, -3.0f});
    REQUIRE(root.isValid());
    CHECK(root.name() == "car");
    CHECK(root.getTransform().position == glm::vec3(2.0f, 0.0f, -3.0f));
    CHECK_FALSE(root.hasComponent<rm::MeshRendererComponent>());

    const std::vector<rm::GameObject> top = root.children();
    REQUIRE(top.size() == 1);
    const rm::GameObject car = top[0];
    CHECK(car.name() == "Car");
    REQUIRE(car.hasComponent<rm::MeshRendererComponent>());
    CHECK(car.getComponent<rm::MeshRendererComponent>().mesh == kBodyMesh);
    CHECK(car.getComponent<rm::MeshRendererComponent>().material == kPaint);

    REQUIRE(car.children().size() == 1);
    const rm::GameObject axle = car.children()[0];
    CHECK(axle.name() == "Axle");
    CHECK_FALSE(axle.hasComponent<rm::MeshRendererComponent>());
    CHECK(axle.getTransform().position == glm::vec3(0.0f, -0.5f, 0.0f));

    REQUIRE(axle.children().size() == 1);
    const rm::GameObject wheel = axle.children()[0];
    REQUIRE(wheel.hasComponent<rm::MeshRendererComponent>());
    // A node without a material gets the default one rather than none.
    CHECK(wheel.getComponent<rm::MeshRendererComponent>().material == rm::builtin::kDefaultMaterial);
    const glm::vec3 wheelWorld(wheel.worldMatrix()[3]);
    CHECK(wheelWorld.x == Approx(3.0f));
    CHECK(wheelWorld.y == Approx(-0.5f));
    CHECK(wheelWorld.z == Approx(-3.0f));
}

TEST_CASE("Dropped assets land on what the ray hits, else on the ground, else at the fallback", "[editor][assets]")
{
    rm::ResourceRegistry resources;
    REQUIRE(resources.addMesh(kBodyMesh, rm::MeshHandle{.index = 0}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(kPaint, rm::MaterialHandle{.index = 0}).has_value());
    rm::Scene scene;
    rm::GameObject box = scene.createGameObject("Box");
    box.getTransform().position = {0.0f, 0.0f, -5.0f};
    box.addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = kBodyMesh, .material = kPaint});
    scene.updateWorldTransforms();
    const glm::vec3 fallback(7.0f, 7.0f, 7.0f);

    // Straight at the unit cube's front face (z = -4.5).
    const glm::vec3 onBox = editor::dropPoint(
        scene, resources, editor::Ray{.origin = {0.0f, 0.0f, 0.0f}, .direction = {0.0f, 0.0f, -1.0f}}, fallback);
    CHECK(onBox.z == Approx(-4.5f));

    // Down from y = 2 at 45 degrees, missing the box: the ground two metres ahead.
    const glm::vec3 onGround = editor::dropPoint(
        scene, resources, editor::Ray{.origin = {10.0f, 2.0f, 0.0f}, .direction = glm::normalize(glm::vec3(0, -1, -1))},
        fallback);
    CHECK(onGround.x == Approx(10.0f));
    CHECK(onGround.y == Approx(0.0f).margin(1e-5));
    CHECK(onGround.z == Approx(-2.0f));

    // Up into the sky, and down from below the ground: nothing to land on.
    CHECK(editor::dropPoint(scene, resources,
                            editor::Ray{.origin = {10.0f, 2.0f, 0.0f}, .direction = {0.0f, 1.0f, 0.0f}},
                            fallback) == fallback);
    CHECK(editor::dropPoint(scene, resources,
                            editor::Ray{.origin = {10.0f, -2.0f, 0.0f}, .direction = {0.0f, -1.0f, 0.0f}},
                            fallback) == fallback);
}

TEST_CASE("Thumbnail draws cover the model's registered meshes and the camera sees all of them", "[editor][assets]")
{
    rm::ResourceRegistry resources;
    REQUIRE(resources.addMesh(kBodyMesh, rm::MeshHandle{.index = 0}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(kPaint, rm::MaterialHandle{.index = 0}).has_value());
    REQUIRE(resources.addMaterial(rm::builtin::kDefaultMaterial, rm::MaterialHandle{.index = 1}).has_value());

    // The wheel's mesh is not registered, so only the body is drawn.
    const editor::ModelDraws draws = editor::modelDraws(carModel(), resources);
    REQUIRE(draws.draws.size() == 1);
    CHECK(draws.boundsMin == glm::vec3(-0.5f));
    CHECK(draws.boundsMax == glm::vec3(0.5f));

    REQUIRE(resources.addMesh(kWheelMesh, rm::MeshHandle{.index = 1}, rm::primitives::cube()).has_value());
    const editor::ModelDraws both = editor::modelDraws(carModel(), resources);
    REQUIRE(both.draws.size() == 2);
    CHECK(both.draws[1].material.index == 1); // the default material
    // The wheel's cube sits at (1, -0.5, 0).
    CHECK(both.boundsMax.x == Approx(1.5f));
    CHECK(both.boundsMin.y == Approx(-1.0f));

    const rm::Camera camera = editor::thumbnailCamera(both.boundsMin, both.boundsMax);
    const glm::vec3 center = (both.boundsMin + both.boundsMax) * 0.5f;
    const float radius = glm::length(both.boundsMax - both.boundsMin) * 0.5f;
    const float distance = glm::length(camera.position - center);
    CHECK(distance * std::sin(camera.verticalFov * 0.5f) > radius);
    CHECK(camera.nearPlane < distance - radius);
    CHECK(camera.farPlane > distance + radius);
}
