// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Serialization/PrefabSerializerTests.cpp
//  Description: Tests of rm.prefab files and of prefab instances in scene files: only differences are saved, prefab
//               changes reach instances on load, fixtures of every format version and load errors.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PrefabLibrary.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace
{

const rm::Guid kPrefab(3, 100);
const rm::Guid kPrefabRoot(3, 10);
const rm::Guid kPrefabBulb(3, 11);

rm::ComponentRegistry makeTypes()
{
    rm::ComponentRegistry types;
    rm::registerSceneTypes(types);
    return types;
}

std::filesystem::path fixture(const char* format, int version)
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / format /
           ("v" + std::to_string(version) + ".json");
}

// The street lamp of the rm.prefab fixture, with the bulb's intensity as given.
std::unique_ptr<rm::Scene> makeLamp(float bulbIntensity)
{
    auto content = std::make_unique<rm::Scene>();
    rm::GameObject post = *content->createGameObjectWithId(kPrefabRoot, "Street Lamp");
    post.getTransform().scale = {0.2f, 4.0f, 0.2f};
    post.addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.mesh = rm::builtin::kCylinderMesh, .material = rm::builtin::kDefaultMaterial});
    rm::GameObject bulb = *content->createGameObjectWithId(kPrefabBulb, "Bulb");
    bulb.getTransform().position = {0.0f, 0.6f, 0.0f};
    bulb.addComponent<rm::LightComponent>(rm::LightComponent{.intensity = bulbIntensity, .range = 8.0f});
    REQUIRE(bulb.setParent(post, false));
    return content;
}

rm::PrefabLibrary makeLibrary(float bulbIntensity)
{
    rm::PrefabLibrary prefabs;
    REQUIRE(prefabs.add(kPrefab, makeLamp(bulbIntensity)).has_value());
    return prefabs;
}

} // namespace

TEST_CASE("Prefab files load back identically", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    const std::unique_ptr<rm::Scene> original = makeLamp(5.0f);
    const std::string text = rm::serializePrefab(*original, types);
    CHECK(text.starts_with("{\n  \"format\": \"rm.prefab\",\n  \"version\": 2,"));
    CHECK(text.find("\"environment\"") == std::string::npos);

    rm::Scene loaded;
    REQUIRE(rm::deserializePrefab(text, "memory", types, loaded).has_value());
    CHECK(rm::serializePrefab(loaded, types) == text);

    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path path = directory.path() / "Prefabs" / "Lamp.rmprefab";
    REQUIRE(rm::savePrefab(path, *original, types).has_value());
    rm::Scene fromFile;
    REQUIRE(rm::loadPrefab(path, types, fromFile).has_value());
    CHECK(rm::serializePrefab(fromFile, types) == text);
}

TEST_CASE("Version 1 prefab files load", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    rm::Scene content;
    REQUIRE(rm::loadPrefab(fixture("rm.prefab", 1), types, content).has_value());
    REQUIRE(content.rootObjects().size() == 1);
    rm::GameObject post = content.findByGuid(kPrefabRoot);
    CHECK(post.name() == "Street Lamp");
    CHECK(post.getTransform().scale == glm::vec3(0.2f, 4.0f, 0.2f));
    REQUIRE(post.children().size() == 1);
    CHECK(post.children()[0].getComponent<rm::LightComponent>().intensity == 5.0f);
}

TEST_CASE("Version 2 prefab files with curved ramps load", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    rm::Scene content;
    REQUIRE(rm::loadPrefab(fixture("rm.prefab", 2), types, content).has_value());
    REQUIRE(content.rootObjects().size() == 1);
    const auto& shape = content.findByGuid(content.rootObjects()[0]).getComponent<rm::ShapeComponent>();
    CHECK(shape.size == glm::vec3(4.0f, 1.0f, 4.0f));
    CHECK(shape.laneWidth == 2.0f);
}

TEST_CASE("Scenes save only what differs from the prefab", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    const rm::PrefabLibrary prefabs = makeLibrary(5.0f);
    rm::Scene scene;
    rm::GameObject lamp = *rm::instantiatePrefab(prefabs, kPrefab, types, scene);
    lamp.setName("Lamp A");
    lamp.getTransform().position = {5.0f, 0.0f, -2.0f};
    rm::GameObject bulb = lamp.children()[0];
    bulb.getComponent<rm::LightComponent>().intensity = 9.0f;

    const std::string text = rm::serializeScene(scene, types, &prefabs);
    CHECK(text.find("\"source\": \"" + kPrefabRoot.toString() + "\"") != std::string::npos);
    CHECK(text.find("\"name\": \"Lamp A\"") != std::string::npos);
    CHECK(text.find("\"intensity\": 9.0") != std::string::npos);
    CHECK(text.find("MeshRenderer") == std::string::npos);
    CHECK(text.find("\"scale\"") == std::string::npos);
    CHECK(text.find("\"range\"") == std::string::npos);
    CHECK(text.find("\"active\"") == std::string::npos);

    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", types, loaded, &prefabs).has_value());
    CHECK(rm::serializeScene(loaded, types, &prefabs) == text);
    rm::GameObject loadedLamp = loaded.findByGuid(lamp.guid());
    CHECK(loadedLamp.name() == "Lamp A");
    CHECK(loadedLamp.getTransform().position == glm::vec3(5.0f, 0.0f, -2.0f));
    CHECK(loadedLamp.getTransform().scale == glm::vec3(0.2f, 4.0f, 0.2f));
    CHECK(loadedLamp.getComponent<rm::MeshRendererComponent>().mesh == rm::builtin::kCylinderMesh);
    CHECK(loadedLamp.getComponent<rm::PrefabInstanceComponent>().source == kPrefabRoot);
    CHECK(loaded.findByGuid(bulb.guid()).getComponent<rm::LightComponent>().intensity == 9.0f);

    // Without the prefab every property is saved, with a warning per object.
    const rm::test::LogCapture capture;
    const std::string full = rm::serializeScene(scene, types);
    CHECK(full.find("MeshRenderer") != std::string::npos);
    CHECK(full.find("\"range\"") != std::string::npos);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 2);
}

TEST_CASE("Prefab changes reach instances when the scene is loaded", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    const rm::PrefabLibrary before = makeLibrary(5.0f);
    rm::Scene scene;
    rm::GameObject overridden = *rm::instantiatePrefab(before, kPrefab, types, scene);
    overridden.children()[0].getComponent<rm::LightComponent>().intensity = 9.0f;
    rm::GameObject plain = *rm::instantiatePrefab(before, kPrefab, types, scene);
    const std::string text = rm::serializeScene(scene, types, &before);

    const rm::PrefabLibrary after = makeLibrary(2.0f);
    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", types, loaded, &after).has_value());
    CHECK(loaded.findByGuid(overridden.guid()).children()[0].getComponent<rm::LightComponent>().intensity == 9.0f);
    CHECK(loaded.findByGuid(plain.guid()).children()[0].getComponent<rm::LightComponent>().intensity == 2.0f);
}

TEST_CASE("Version 3 scene files with prefab instances load", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    auto content = std::make_unique<rm::Scene>();
    REQUIRE(rm::loadPrefab(fixture("rm.prefab", 1), types, *content).has_value());
    rm::PrefabLibrary prefabs;
    REQUIRE(prefabs.add(kPrefab, std::move(content)).has_value());

    rm::Scene scene;
    REQUIRE(rm::loadScene(fixture("rm.scene", 3), types, scene, &prefabs).has_value());
    REQUIRE(scene.objectCount() == 4);
    rm::GameObject lamp = scene.findByGuid(scene.rootObjects()[0]);
    CHECK(lamp.name() == "Lamp A");
    CHECK(lamp.isActive());
    CHECK(lamp.getTransform().position == glm::vec3(5.0f, 0.0f, -2.0f));
    CHECK(lamp.getTransform().scale == glm::vec3(0.2f, 4.0f, 0.2f));
    CHECK(lamp.getComponent<rm::MeshRendererComponent>().mesh == rm::builtin::kCylinderMesh);
    REQUIRE(lamp.children().size() == 1);
    const rm::LightComponent& light = lamp.children()[0].getComponent<rm::LightComponent>();
    CHECK(light.intensity == 9.0f);
    CHECK(light.range == 8.0f);
    CHECK(scene.findByGuid(scene.rootObjects()[1]).isFolder());

    // Curved ramps of version 3 turned along a circle; they load as the box that turn filled.
    const auto& ramp = scene.findByGuid(scene.rootObjects()[2]).getComponent<rm::ShapeComponent>();
    CHECK(ramp.laneWidth == 2.0f);
    CHECK(glm::length(ramp.size - glm::vec3(6.0f, 1.0f, 6.0f)) < 1e-4f);
}

TEST_CASE("Prefab problems in files report where they are and leave the scene unchanged", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    const rm::PrefabLibrary prefabs = makeLibrary(5.0f);
    rm::Scene scene;
    scene.createGameObject("Existing");
    const std::string before = rm::serializeScene(scene, types, &prefabs);
    const std::string head =
        R"({"format": "rm.scene", "version": 3, "data": {"objects": [{"id": "0000000000000004000000000000000a", "parent": null, )";
    const std::string prefab =
        R"("prefab": {"id": ")" + kPrefab.toString() + R"(", "source": ")" + kPrefabRoot.toString() + R"("})";

    struct Case
    {
        std::string text;
        std::string expected;
    };
    const std::vector<Case> cases{
        {head + R"("prefab": {"id": "00000000000000030000000000000065", "source": ")" + kPrefabRoot.toString() +
             R"("}}]}})",
         "/data/objects/0/prefab/id: prefab 00000000000000030000000000000065 is not loaded"},
        {head + R"("prefab": {"id": ")" + kPrefab.toString() +
             R"(", "source": "0000000000000003000000000000000f"}}]}})",
         "/data/objects/0/prefab/source"},
        {head + R"("prefab": {"id": ")" + kPrefab.toString() + R"("}}]}})",
         "/data/objects/0/prefab: must be an object"},
        {head + prefab + R"(, "components": {"Camera": {}}}]}})",
         "/data/objects/0/components/Camera: is not on the prefab's object"},
        {head + prefab + R"(, "components": {"Wobbler": {}}}]}})", "/data/objects/0/components/Wobbler"},
        {head + prefab + R"(, "folder": false}]}})", "/data/objects/0/folder"},
        {head + prefab + R"(, "components": {"Transform": {"scale": "big"}}}]}})",
         "/data/objects/0/components/Transform/scale"},
    };
    for (const Case& testCase : cases)
    {
        CAPTURE(testCase.text);
        const auto result = rm::deserializeScene(testCase.text, "broken.rmscene", types, scene, &prefabs);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().message.starts_with("broken.rmscene: "));
        CHECK(result.error().message.find(testCase.expected) != std::string::npos);
        CHECK(rm::serializeScene(scene, types, &prefabs) == before);
    }

    // Without the library the prefab cannot be found.
    CHECK_FALSE(rm::deserializeScene(head + prefab + "}]}}", "broken.rmscene", types, scene).has_value());
}

TEST_CASE("Broken prefab files are rejected", "[serialization][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    const std::string object = R"({"id": "0000000000000001000000000000000a", "parent": null})";
    const std::string other = R"({"id": "0000000000000001000000000000000b", "parent": null})";
    rm::Scene content;
    CHECK(
        rm::deserializePrefab(R"({"format": "rm.prefab", "version": 1, "data": {"objects": []}})", "p", types, content)
            .error()
            .message.find("exactly one root object") != std::string::npos);
    CHECK(rm::deserializePrefab(R"({"format": "rm.prefab", "version": 1, "data": {"objects": [)" + object + ", " +
                                    other + "]}}",
                                "p", types, content)
              .error()
              .message.find("exactly one root object") != std::string::npos);
    CHECK(
        rm::deserializePrefab(
            R"({"format": "rm.prefab", "version": 1, "data": {"objects": [{"id": "0000000000000001000000000000000a", "parent": null, "prefab": {"id": "00000000000000030000000000000064", "source": "0000000000000003000000000000000a"}}]}})",
            "p", types, content)
            .error()
            .message.find("prefabs cannot contain prefab instances") != std::string::npos);
    CHECK(rm::deserializePrefab(R"({"format": "rm.scene", "version": 1, "data": {"objects": []}})", "p", types, content)
              .error()
              .message.find("/format") != std::string::npos);
    CHECK(content.objectCount() == 0);
}
