// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Scene/PrefabTests.cpp
//  Description: Tests of the prefab library and of creating prefab instances in a scene.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PrefabLibrary.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>

namespace
{

const rm::Guid kPrefab(5, 1);

// A lamp post with a light bulb child.
std::unique_ptr<rm::Scene> makeLampPrefab()
{
    auto content = std::make_unique<rm::Scene>();
    rm::GameObject post = content->createGameObject("Lamp Post");
    post.getTransform().scale = {0.2f, 4.0f, 0.2f};
    post.addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.mesh = rm::builtin::kCylinderMesh, .material = rm::builtin::kDefaultMaterial});
    rm::GameObject bulb = content->createGameObject("Bulb");
    bulb.getTransform().position = {0.0f, 0.6f, 0.0f};
    bulb.addComponent<rm::LightComponent>(rm::LightComponent{.intensity = 5.0f});
    REQUIRE(bulb.setParent(post, false));
    return content;
}

rm::ComponentRegistry makeTypes()
{
    rm::ComponentRegistry types;
    rm::registerSceneTypes(types);
    return types;
}

} // namespace

TEST_CASE("The prefab library accepts prefabs with one root object", "[scene][prefab]")
{
    rm::PrefabLibrary prefabs;
    REQUIRE(prefabs.add(kPrefab, makeLampPrefab()).has_value());
    REQUIRE(prefabs.find(kPrefab) != nullptr);
    CHECK(prefabs.find(kPrefab)->objectCount() == 2);
    CHECK(prefabs.find(rm::Guid(5, 2)) == nullptr);

    CHECK_FALSE(prefabs.add(kPrefab, makeLampPrefab()).has_value());
    CHECK_FALSE(prefabs.add(rm::Guid(), makeLampPrefab()).has_value());
    CHECK_FALSE(prefabs.add(rm::Guid(5, 3), std::make_unique<rm::Scene>()).has_value());
    auto twoRoots = makeLampPrefab();
    twoRoots->createGameObject("Second");
    CHECK_FALSE(prefabs.add(rm::Guid(5, 4), std::move(twoRoots)).has_value());

    // Prefabs inside prefabs are not supported.
    auto nested = std::make_unique<rm::Scene>();
    REQUIRE(rm::instantiatePrefab(prefabs, kPrefab, makeTypes(), *nested).has_value());
    CHECK(prefabs.add(rm::Guid(5, 5), std::move(nested)).error().code == rm::ErrorCode::Unsupported);
}

TEST_CASE("Instantiating a prefab copies its objects with new GUIDs", "[scene][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    rm::PrefabLibrary prefabs;
    REQUIRE(prefabs.add(kPrefab, makeLampPrefab()).has_value());
    const rm::Scene& content = *prefabs.find(kPrefab);
    const rm::Guid sourceRoot = content.rootObjects()[0];

    rm::Scene scene;
    rm::GameObject street = scene.createFolder("Street");
    rm::Result<rm::GameObject> first = rm::instantiatePrefab(prefabs, kPrefab, types, scene, street);
    REQUIRE(first.has_value());
    rm::Result<rm::GameObject> second = rm::instantiatePrefab(prefabs, kPrefab, types, scene);
    REQUIRE(second.has_value());
    CHECK(scene.objectCount() == 5);

    CHECK(first->parent() == street);
    CHECK(first->name() == "Lamp Post");
    CHECK(first->guid() != sourceRoot);
    CHECK(first->guid() != second->guid());
    CHECK(first->getTransform().scale == glm::vec3(0.2f, 4.0f, 0.2f));
    CHECK(first->getComponent<rm::MeshRendererComponent>().mesh == rm::builtin::kCylinderMesh);
    const auto* instance = first->tryGetComponent<rm::PrefabInstanceComponent>();
    REQUIRE(instance != nullptr);
    CHECK(instance->prefab == kPrefab);
    CHECK(instance->source == sourceRoot);

    REQUIRE(first->children().size() == 1);
    const rm::GameObject bulb = first->children()[0];
    CHECK(bulb.name() == "Bulb");
    CHECK(bulb.getComponent<rm::LightComponent>().intensity == 5.0f);
    CHECK(bulb.getComponent<rm::PrefabInstanceComponent>().source != sourceRoot);

    // Instances are independent copies.
    first->getTransform().position = {3.0f, 0.0f, 0.0f};
    CHECK(second->getTransform().position == glm::vec3(0.0f));

    CHECK(rm::instantiatePrefab(prefabs, rm::Guid(5, 9), types, scene).error().code == rm::ErrorCode::NotFound);
    rm::Scene other;
    CHECK_FALSE(rm::instantiatePrefab(prefabs, kPrefab, types, other, street).has_value());
}

TEST_CASE("A folder prefab can only be placed at the root or in a folder", "[scene][prefab]")
{
    const rm::ComponentRegistry types = makeTypes();
    auto content = std::make_unique<rm::Scene>();
    rm::GameObject folder = content->createFolder("Props");
    REQUIRE(content->createGameObject("Crate").setParent(folder));
    rm::PrefabLibrary prefabs;
    REQUIRE(prefabs.add(kPrefab, std::move(content)).has_value());

    rm::Scene scene;
    rm::GameObject object = scene.createGameObject("Object");
    CHECK_FALSE(rm::instantiatePrefab(prefabs, kPrefab, types, scene, object).has_value());
    rm::Result<rm::GameObject> instance = rm::instantiatePrefab(prefabs, kPrefab, types, scene);
    REQUIRE(instance.has_value());
    CHECK(instance->isFolder());
    CHECK(instance->children().size() == 1);
}
