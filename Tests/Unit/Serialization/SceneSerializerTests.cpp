// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Serialization/SceneSerializerTests.cpp
//  Description: Tests of rm.scene files: round trips, deterministic output, fixtures of every format version,
//               unknown data, error reporting that leaves the scene unchanged, and atomic saving.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <filesystem>
#include <format>
#include <string>
#include <vector>

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

// A scene using every property type: a hierarchy, an inactive object, all render components and a custom
// environment.
void fillScene(rm::Scene& scene)
{
    rm::GameObject box = scene.createGameObject("Box");
    box.getTransform().position = {0.1f, -2.5f, 3.0f};
    box.getTransform().rotation = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));
    box.getTransform().scale = {1.0f, 2.0f, 0.5f};
    box.addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.mesh = rm::builtin::kCubeMesh, .material = rm::builtin::kDefaultMaterial});

    rm::GameObject lamp = scene.createGameObject("Lamp \"quoted\"");
    lamp.addComponent<rm::LightComponent>(rm::LightComponent{.type = rm::LightType::Spot,
                                                             .color = {1.0f, 0.25f, 0.125f},
                                                             .intensity = 33.3f,
                                                             .range = 7.0f,
                                                             .innerConeAngle = 0.2f,
                                                             .outerConeAngle = 0.4f,
                                                             .castsShadows = true});
    REQUIRE(lamp.setParent(box));
    lamp.setActive(false);

    rm::GameObject camera = scene.createGameObject("Camera");
    camera.addComponent<rm::CameraComponent>(rm::CameraComponent{.verticalFov = 0.9f, .primary = false});

    scene.environment().sky.reset();
    scene.environment().fog = rm::FogSettings{.color = {0.3f, 0.3f, 0.35f}, .start = 1.0f, .end = 2.0f};
}

std::filesystem::path fixture(int version)
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / "rm.scene" / std::format("v{}.json", version);
}

} // namespace

TEST_CASE("A saved scene loads back identically", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene original;
    fillScene(original);
    const std::string text = rm::serializeScene(original, registry);

    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", registry, loaded).has_value());
    CHECK(rm::serializeScene(loaded, registry) == text);

    REQUIRE(loaded.objectCount() == 3);
    rm::GameObject box = loaded.findByGuid(original.rootObjects()[0]);
    REQUIRE(box.isValid());
    CHECK(box.name() == "Box");
    CHECK(box.getTransform().position == glm::vec3(0.1f, -2.5f, 3.0f));
    CHECK(box.getTransform().rotation == original.findByGuid(box.guid()).getTransform().rotation);
    CHECK(box.getComponent<rm::MeshRendererComponent>().mesh == rm::builtin::kCubeMesh);
    REQUIRE(box.children().size() == 1);
    const rm::GameObject lamp = box.children()[0];
    CHECK(lamp.name() == "Lamp \"quoted\"");
    CHECK_FALSE(lamp.isActive());
    CHECK(lamp.getComponent<rm::LightComponent>().type == rm::LightType::Spot);
    CHECK(lamp.getComponent<rm::LightComponent>().intensity == 33.3f);
    CHECK_FALSE(loaded.findByGuid(original.rootObjects()[1]).getComponent<rm::CameraComponent>().primary);
    CHECK_FALSE(loaded.environment().sky.has_value());
    REQUIRE(loaded.environment().fog.has_value());
    CHECK(loaded.environment().fog->end == 2.0f);
}

TEST_CASE("Object lists copy subtrees back under their parents", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    fillScene(scene);
    rm::GameObject box = scene.findByGuid(scene.rootObjects()[0]);
    rm::GameObject lamp = box.children()[0];
    const rm::Guid boxId = box.guid();
    const rm::Guid lampId = lamp.guid();
    const std::string before = rm::serializeScene(scene, registry);

    // A child subtree keeps its parent.
    const std::string lampText = rm::serializeObjects(scene, std::vector{lampId}, registry);
    lamp.destroy();
    const auto lampRoots = rm::deserializeObjects(lampText, "lamp", registry, scene);
    REQUIRE(lampRoots.has_value());
    CHECK(*lampRoots == std::vector{lampId});
    CHECK(rm::serializeScene(scene, registry) == before);

    // A root subtree with its children; it comes back as the last root.
    const std::string boxText = rm::serializeObjects(scene, std::vector{boxId}, registry);
    scene.findByGuid(boxId).destroy();
    CHECK(scene.objectCount() == 1);
    const auto boxRoots = rm::deserializeObjects(boxText, "box", registry, scene);
    REQUIRE(boxRoots.has_value());
    CHECK(*boxRoots == std::vector{boxId});
    CHECK(scene.objectCount() == 3);
    rm::GameObject restored = scene.findByGuid(boxId);
    REQUIRE(restored.children().size() == 1);
    CHECK(restored.children()[0].guid() == lampId);
    restored.setSiblingIndex(0);
    CHECK(rm::serializeScene(scene, registry) == before);
}

TEST_CASE("Object lists fail without changing the scene", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    fillScene(scene);
    const rm::Guid boxId = scene.rootObjects()[0];
    const rm::Guid lampId = scene.findByGuid(boxId).children()[0].guid();
    const std::string lampText = rm::serializeObjects(scene, std::vector{lampId}, registry);
    const std::string before = rm::serializeScene(scene, registry);

    // The GUIDs are still in use.
    const auto duplicate = rm::deserializeObjects(lampText, "lamp", registry, scene);
    REQUIRE_FALSE(duplicate.has_value());
    CHECK(duplicate.error().message.find("already in the scene") != std::string::npos);

    // The parent is gone.
    rm::Scene other;
    const auto orphan = rm::deserializeObjects(lampText, "lamp", registry, other);
    REQUIRE_FALSE(orphan.has_value());
    CHECK(orphan.error().message.find("neither in the scene") != std::string::npos);
    CHECK(other.objectCount() == 0);

    CHECK_FALSE(rm::deserializeObjects("{", "broken", registry, scene).has_value());
    CHECK(rm::serializeScene(scene, registry) == before);
}

TEST_CASE("Scene files are readable and deterministic", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    fillScene(scene);
    const std::string text = rm::serializeScene(scene, registry);
    CHECK(text == rm::serializeScene(scene, registry));
    CHECK(text.starts_with("{\n  \"format\": \"rm.scene\",\n  \"version\": 5,"));
    CHECK(text.find("\"renderPreset\"") == std::string::npos);
    CHECK(text.find("\"folder\"") == std::string::npos);
    CHECK(text.find("\"type\": \"Spot\"") != std::string::npos);
    CHECK(text.find("0.1,") != std::string::npos);
    CHECK(text.find("\"sky\": null") != std::string::npos);
    CHECK(text.find(rm::builtin::kCubeMesh.toString()) != std::string::npos);
    CHECK(text.find("WorldTransform") == std::string::npos);
}

TEST_CASE("Version 1 scene files load", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(fixture(1), registry, scene).has_value());

    REQUIRE(scene.objectCount() == 3);
    REQUIRE(scene.rootObjects().size() == 2);
    rm::GameObject post = scene.findByGuid(scene.rootObjects()[0]);
    CHECK(post.name() == "Lamp Post");
    CHECK(post.getComponent<rm::MeshRendererComponent>().mesh == rm::builtin::kCylinderMesh);
    CHECK(post.getComponent<rm::MeshRendererComponent>().material == rm::builtin::kDefaultMaterial);
    REQUIRE(post.children().size() == 1);
    const rm::GameObject lamp = post.children()[0];
    CHECK_FALSE(lamp.isActive());
    CHECK(lamp.getComponent<rm::LightComponent>().castsShadows);
    CHECK(glm::length(glm::vec3(lamp.worldMatrix()[3]) - glm::vec3(2.0f, 3.0f, -3.0f)) < 1e-5f);
    CHECK(scene.findByGuid(scene.rootObjects()[1]).getComponent<rm::CameraComponent>().farPlane == 500.0f);
    REQUIRE(scene.environment().sky.has_value());
    CHECK(scene.environment().sky->haze == 2.5f);
    REQUIRE(scene.environment().fog.has_value());
    CHECK(scene.environment().fog->skyAmount == 0.75f);
}

TEST_CASE("Version 2 scene files with folders load", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(fixture(2), registry, scene).has_value());

    REQUIRE(scene.objectCount() == 4);
    REQUIRE(scene.rootObjects().size() == 1);
    rm::GameObject lighting = scene.findByGuid(scene.rootObjects()[0]);
    CHECK(lighting.isFolder());
    CHECK(lighting.name() == "Lighting");
    CHECK_FALSE(lighting.hasComponent<rm::TransformComponent>());
    REQUIRE(lighting.children().size() == 2);
    const rm::GameObject night = lighting.children()[0];
    CHECK(night.isFolder());
    CHECK_FALSE(night.isActive());
    REQUIRE(night.children().size() == 1);
    CHECK(night.children()[0].getComponent<rm::LightComponent>().type == rm::LightType::Directional);
    const rm::GameObject torch = lighting.children()[1];
    CHECK_FALSE(torch.isFolder());
    CHECK(glm::vec3(torch.worldMatrix()[3]) == glm::vec3(1.0f, 2.0f, 3.0f));
}

TEST_CASE("Version 4 scene files with curved ramps load", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(fixture(4), registry, scene).has_value());
    CHECK(scene.environment().renderPreset.empty());
    REQUIRE(scene.objectCount() == 1);
    const auto& shape = scene.findByGuid(scene.rootObjects()[0]).getComponent<rm::ShapeComponent>();
    CHECK(shape.kind == rm::geometry::ShapeKind::CurvedRamp);
    CHECK(shape.size == glm::vec3(5.0f, 1.5f, 3.0f));
    CHECK(shape.angleDegrees == 180.0f);
    CHECK(shape.laneWidth == 1.5f);
}

TEST_CASE("Version 5 scenes keep their game preset through round trips", "[serialization]")
{
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(fixture(5), registry, scene));
    CHECK(scene.environment().renderPreset == "PS1 Widescreen");
    rm::Scene copy;
    REQUIRE(rm::deserializeScene(rm::serializeScene(scene, registry), "memory", registry, copy));
    CHECK(copy.environment().renderPreset == "PS1 Widescreen");
    scene.environment().renderPreset = "Unavailable preset";
    const rm::test::LogCapture log;
    REQUIRE(rm::deserializeScene(rm::serializeScene(scene, registry), "memory", registry, copy));
    CHECK(copy.environment().renderPreset == "Unavailable preset");
    CHECK(log.countAtLeast(rm::LogLevel::Warn) > 0);
}

TEST_CASE("Folders are saved and loaded", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene original;
    rm::GameObject folder = original.createFolder("Props");
    rm::GameObject inner = original.createFolder("Inner");
    REQUIRE(inner.setParent(folder));
    inner.setActive(false);
    rm::GameObject crate = original.createGameObject("Crate");
    crate.getTransform().position = {4.0f, 0.0f, 0.0f};
    REQUIRE(crate.setParent(inner));
    const std::string text = rm::serializeScene(original, registry);
    CHECK(text.find("\"folder\": true") != std::string::npos);

    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", registry, loaded).has_value());
    CHECK(rm::serializeScene(loaded, registry) == text);
    const rm::GameObject loadedInner = loaded.findByGuid(inner.guid());
    CHECK(loadedInner.isFolder());
    CHECK_FALSE(loadedInner.isActive());
    CHECK(loadedInner.parent().guid() == folder.guid());
    const rm::GameObject loadedCrate = loaded.findByGuid(crate.guid());
    CHECK_FALSE(loadedCrate.isFolder());
    CHECK(loadedCrate.getTransform().position == glm::vec3(4.0f, 0.0f, 0.0f));
}

TEST_CASE("Unknown components are kept and unknown fields are reported", "[serialization]")
{
    const rm::test::LogCapture capture;
    const rm::ComponentRegistry registry = makeRegistry();
    const std::string text = R"({"format": "rm.scene", "version": 1, "data": {"objects": [
        {"id": "0000000000000001000000000000000a", "parent": null, "components": {
            "Metadata": {"name": "Thing", "active": true, "colour": "red"},
            "Wobbler": {"speed": 3, "axis": [0, 1, 0]}}}]}})";
    rm::Scene scene;
    REQUIRE(rm::deserializeScene(text, "memory", registry, scene).has_value());
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 2);
    CHECK(scene.environment().sky.has_value());

    const std::string saved = rm::serializeScene(scene, registry);
    CHECK(saved.find("\"Wobbler\": {\n") != std::string::npos);
    CHECK(saved.find("\"speed\": 3") != std::string::npos);
    CHECK(saved.find("colour") == std::string::npos);
}

TEST_CASE("Broken scene files report where the problem is and leave the scene unchanged", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    fillScene(scene);
    const std::string before = rm::serializeScene(scene, registry);
    const std::string object = R"("id": "0000000000000001000000000000000a", "parent": null)";

    struct Case
    {
        std::string text;
        std::string expected;
    };
    const std::vector<Case> cases{
        {"{ not json", "invalid JSON"},
        {R"({"format": "rm.prefab", "version": 1, "data": {}})", "/format"},
        {R"({"format": "rm.scene", "version": 99, "data": {}})", "version 99"},
        {R"({"format":"rm.scene","version":5,"data":{"environment":{"renderPreset":4},"objects":[]}})",
         "/data/environment/renderPreset"},
        {R"({"format": "rm.scene", "version": 1, "data": {"objects": 3}})", "/data/objects"},
        {R"({"format": "rm.scene", "version": 1, "data": {"objects": [{)" + object +
             R"(, "components": {"Light": {"range": 0}}}]}})",
         "/data/objects/0/components/Light"},
        {R"({"format": "rm.scene", "version": 1, "data": {"objects": [{)" + object +
             R"(, "components": {"Light": {"type": "Laser"}}}]}})",
         "/data/objects/0/components/Light/type: must be one of: Directional, Point, Spot"},
        {R"({"format": "rm.scene", "version": 1, "data": {"objects": [{)" + object + R"(}, {)" + object + R"(}]}})",
         "/data/objects/1/id"},
        {R"({"format": "rm.scene", "version": 1, "data": {"objects": [{"id": "0000000000000001000000000000000b",
             "parent": "0000000000000001000000000000000a"}]}})",
         "/data/objects/0/parent"},
        {R"({"format": "rm.scene", "version": 1, "data": {"environment": {"fog": {"start": 9, "end": 3}}, "objects": []}})",
         "/data/environment/fog"},
        {R"({"format": "rm.scene", "version": 2, "data": {"objects": [{)" + object + R"(, "folder": 1}]}})",
         "/data/objects/0/folder: must be true or false"},
        {R"({"format": "rm.scene", "version": 2, "data": {"objects": [{)" + object +
             R"(, "folder": true, "components": {"Transform": {}}}]}})",
         "/data/objects/0/components/Transform: folders have no components other than Metadata"},
        {R"({"format": "rm.scene", "version": 2, "data": {"objects": [{)" + object +
             R"(, "folder": true, "components": {"Wobbler": {}}}]}})",
         "/data/objects/0/components/Wobbler: folders have no components"},
        {R"({"format": "rm.scene", "version": 2, "data": {"objects": [{)" + object +
             R"(}, {"id": "0000000000000001000000000000000b", "parent": "0000000000000001000000000000000a", "folder": true}]}})",
         "/data/objects/1/parent: a folder can only be inside another folder"},
    };
    for (const Case& testCase : cases)
    {
        CAPTURE(testCase.text);
        const auto result = rm::deserializeScene(testCase.text, "broken.rmscene", registry, scene);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().message.starts_with("broken.rmscene: "));
        CHECK(result.error().message.find(testCase.expected) != std::string::npos);
        CHECK(rm::serializeScene(scene, registry) == before);
    }
}

TEST_CASE("Scenes are saved atomically and loaded from files", "[serialization]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path path = directory.path() / "Scenes" / "Test.rmscene";
    rm::Scene scene;
    fillScene(scene);

    REQUIRE(rm::saveScene(path, scene, registry).has_value());
    CHECK(std::filesystem::exists(path));
    CHECK_FALSE(std::filesystem::exists(path.string() + ".tmp"));
    scene.findByGuid(scene.rootObjects()[0]).setName("Renamed");
    REQUIRE(rm::saveScene(path, scene, registry).has_value());

    rm::Scene loaded;
    REQUIRE(rm::loadScene(path, registry, loaded).has_value());
    CHECK(rm::serializeScene(loaded, registry) == rm::serializeScene(scene, registry));
    CHECK(rm::loadScene(directory.path() / "Missing.rmscene", registry, loaded).error().code ==
          rm::ErrorCode::NotFound);
}
