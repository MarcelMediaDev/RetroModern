// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/ObjectFactoryTests.cpp
//  Description: Unit tests for the objects of the editor's Create menu.
// =====================================================================================================================

#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <string>

using rm::editor::ObjectKind;

TEST_CASE("Every Create menu entry makes a named root object at the position", "[editor][create]")
{
    rm::Scene scene;
    const glm::vec3 position(1.0f, 2.0f, 3.0f);
    for (const rm::editor::ObjectKindInfo& info : rm::editor::objectKinds())
    {
        const rm::GameObject object = rm::editor::createObject(scene, info.kind, position);
        REQUIRE(object.isValid());
        CHECK(object.name() == info.label);
        CHECK_FALSE(object.parent().isValid());
        CHECK(std::string(info.tooltip).size() > 10);
        if (info.kind == ObjectKind::Folder)
        {
            CHECK(object.isFolder());
        }
        else
        {
            CHECK(object.getTransform().position == position);
        }
    }
    CHECK(scene.objectCount() == rm::editor::objectKinds().size());
}

TEST_CASE("Created primitives, lights and cameras have their components", "[editor][create]")
{
    rm::Scene scene;
    const rm::GameObject sphere = rm::editor::createObject(scene, ObjectKind::Sphere, {});
    const auto* renderer = sphere.tryGetComponent<rm::MeshRendererComponent>();
    REQUIRE(renderer != nullptr);
    CHECK(renderer->mesh == rm::builtin::kSphereMesh);
    CHECK(renderer->material == rm::builtin::kDefaultMaterial);

    const rm::GameObject spot = rm::editor::createObject(scene, ObjectKind::SpotLight, {});
    REQUIRE(spot.hasComponent<rm::LightComponent>());
    CHECK(spot.getComponent<rm::LightComponent>().type == rm::LightType::Spot);
    // Lights shine along -Z, which the rotation turns to point down.
    const glm::vec3 shines = spot.getTransform().rotation * glm::vec3(0.0f, 0.0f, -1.0f);
    CHECK(glm::length(shines - glm::vec3(0.0f, -1.0f, 0.0f)) < 1e-5f);

    const rm::GameObject point = rm::editor::createObject(scene, ObjectKind::PointLight, {});
    CHECK(point.getComponent<rm::LightComponent>().type == rm::LightType::Point);

    const rm::GameObject camera = rm::editor::createObject(scene, ObjectKind::Camera, {});
    CHECK(camera.hasComponent<rm::CameraComponent>());

    const rm::GameObject empty = rm::editor::createObject(scene, ObjectKind::Empty, {});
    CHECK_FALSE(empty.hasComponent<rm::MeshRendererComponent>());
}
