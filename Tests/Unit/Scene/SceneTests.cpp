// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Scene/SceneTests.cpp
//  Description: Tests of Scene and GameObject: creation, GUID lookup, components, hierarchy, world transforms and
//  folders.
// =====================================================================================================================

#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cmath>
#include <vector>

namespace
{

struct Health
{
    int points = 100;
};

bool near(const glm::mat4& a, const glm::mat4& b)
{
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            if (std::abs(a[column][row] - b[column][row]) > 1e-4f)
            {
                return false;
            }
        }
    }
    return true;
}

glm::vec3 worldPosition(const rm::GameObject& object)
{
    return glm::vec3(object.worldMatrix()[3]);
}

} // namespace

TEST_CASE("Created objects have an identity and can be found by GUID", "[scene]")
{
    rm::Scene scene;
    rm::GameObject cube = scene.createGameObject("Cube");
    rm::GameObject sphere = scene.createGameObject("Sphere");

    REQUIRE(cube.isValid());
    CHECK(cube.guid().isValid());
    CHECK(cube.guid() != sphere.guid());
    CHECK(cube.name() == "Cube");
    CHECK(cube.isActive());
    CHECK(cube.hasComponent<rm::TransformComponent>());
    CHECK(scene.objectCount() == 2);
    CHECK(scene.findByGuid(sphere.guid()) == sphere);
    CHECK_FALSE(scene.findByGuid(rm::Guid::generate()).isValid());
    CHECK(std::vector<rm::Guid>(scene.rootObjects().begin(), scene.rootObjects().end()) ==
          std::vector<rm::Guid>{cube.guid(), sphere.guid()});
}

TEST_CASE("Objects can be created with a given GUID only once", "[scene]")
{
    rm::Scene scene;
    const rm::Guid id(1, 2);
    const auto first = scene.createGameObjectWithId(id, "First");
    REQUIRE(first.has_value());
    CHECK(first->guid() == id);
    CHECK_FALSE(scene.createGameObjectWithId(id, "Second").has_value());
    CHECK_FALSE(scene.createGameObjectWithId(rm::Guid(), "Nil").has_value());
    CHECK(scene.objectCount() == 1);
}

TEST_CASE("Components can be added, read and removed", "[scene]")
{
    rm::Scene scene;
    rm::GameObject object = scene.createGameObject();
    CHECK_FALSE(object.hasComponent<Health>());
    CHECK(object.tryGetComponent<Health>() == nullptr);

    object.addComponent<Health>(Health{.points = 42});
    REQUIRE(object.hasComponent<Health>());
    CHECK(object.getComponent<Health>().points == 42);
    object.getComponent<Health>().points = 7;
    CHECK(object.tryGetComponent<Health>()->points == 7);

    object.removeComponent<Health>();
    CHECK_FALSE(object.hasComponent<Health>());
}

TEST_CASE("Destroying an object destroys its children and invalidates handles", "[scene]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    rm::GameObject grandchild = scene.createGameObject("Grandchild");
    rm::GameObject other = scene.createGameObject("Other");
    REQUIRE(child.setParent(parent));
    REQUIRE(grandchild.setParent(child));
    const rm::Guid childId = child.guid();

    parent.destroy();
    CHECK_FALSE(parent.isValid());
    CHECK_FALSE(child.isValid());
    CHECK_FALSE(grandchild.isValid());
    CHECK_FALSE(scene.findByGuid(childId).isValid());
    CHECK(other.isValid());
    CHECK(scene.objectCount() == 1);
    REQUIRE(scene.rootObjects().size() == 1);
    CHECK(scene.rootObjects()[0] == other.guid());
}

TEST_CASE("Reparenting keeps the order of children and roots", "[scene]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject first = scene.createGameObject("First");
    rm::GameObject second = scene.createGameObject("Second");
    REQUIRE(second.setParent(parent));
    REQUIRE(first.setParent(parent));

    CHECK(first.parent() == parent);
    CHECK(parent.children() == std::vector<rm::GameObject>{second, first});
    REQUIRE(scene.rootObjects().size() == 1);

    REQUIRE(second.setParent({}));
    CHECK_FALSE(second.parent().isValid());
    CHECK(parent.children() == std::vector<rm::GameObject>{first});
    CHECK(std::vector<rm::Guid>(scene.rootObjects().begin(), scene.rootObjects().end()) ==
          std::vector<rm::Guid>{parent.guid(), second.guid()});
}

TEST_CASE("Objects can be moved among their siblings", "[scene]")
{
    rm::Scene scene;
    rm::GameObject a = scene.createGameObject("A");
    rm::GameObject b = scene.createGameObject("B");
    rm::GameObject c = scene.createGameObject("C");
    CHECK(c.siblingIndex() == 2);
    c.setSiblingIndex(0);
    CHECK(std::vector<rm::Guid>(scene.rootObjects().begin(), scene.rootObjects().end()) ==
          std::vector<rm::Guid>{c.guid(), a.guid(), b.guid()});
    CHECK(a.siblingIndex() == 1);

    rm::GameObject child1 = scene.createGameObject("Child 1");
    rm::GameObject child2 = scene.createGameObject("Child 2");
    REQUIRE(child1.setParent(a));
    REQUIRE(child2.setParent(a));
    child1.setSiblingIndex(99);
    CHECK(a.children() == std::vector<rm::GameObject>{child2, child1});
    CHECK(child1.siblingIndex() == 1);
}

TEST_CASE("Reparenting refuses cycles and other scenes", "[scene]")
{
    rm::Scene scene;
    rm::Scene otherScene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    REQUIRE(child.setParent(parent));

    CHECK_FALSE(parent.setParent(child));
    CHECK_FALSE(parent.setParent(parent));
    CHECK_FALSE(parent.setParent(otherScene.createGameObject()));
    CHECK_FALSE(parent.parent().isValid());
    CHECK(child.parent() == parent);
}

TEST_CASE("World matrices combine the local transforms of all parents", "[scene]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    parent.getTransform().position = {1.0f, 0.0f, 0.0f};
    parent.getTransform().rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    parent.getTransform().scale = glm::vec3(2.0f);
    child.getTransform().position = {0.0f, 0.0f, -1.0f};
    REQUIRE(child.setParent(parent, false));

    // Rotating -Z by 90 degrees about Y gives -X; scaled by 2 and moved by +1 X.
    const glm::vec3 expected{-1.0f, 0.0f, 0.0f};
    CHECK(glm::length(worldPosition(child) - expected) < 1e-5f);

    scene.updateWorldTransforms();
    CHECK(near(child.getComponent<rm::WorldTransformComponent>().matrix, child.worldMatrix()));
    CHECK(near(parent.getComponent<rm::WorldTransformComponent>().matrix, parent.worldMatrix()));
}

TEST_CASE("Reparenting keeps the world transform by default", "[scene]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    parent.getTransform().position = {3.0f, 1.0f, -2.0f};
    parent.getTransform().rotation = glm::angleAxis(glm::radians(30.0f), glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));
    parent.getTransform().scale = glm::vec3(1.5f);
    child.getTransform().position = {0.5f, 2.0f, 1.0f};
    child.getTransform().rotation = glm::angleAxis(glm::radians(-45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    const glm::mat4 before = child.worldMatrix();

    REQUIRE(child.setParent(parent));
    CHECK(near(child.worldMatrix(), before));
    CHECK(glm::length(child.getTransform().scale - glm::vec3(1.0f / 1.5f)) < 1e-5f);

    REQUIRE(child.setParent({}));
    CHECK(near(child.worldMatrix(), before));
}

TEST_CASE("An object is active in the hierarchy only if all parents are", "[scene]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    REQUIRE(child.setParent(parent));
    CHECK(child.isActiveInHierarchy());

    parent.setActive(false);
    CHECK(child.isActive());
    CHECK_FALSE(child.isActiveInHierarchy());
}

TEST_CASE("Folders have no transform and only sit at the root or in other folders", "[scene]")
{
    rm::Scene scene;
    rm::GameObject folder = scene.createFolder("Props");
    CHECK(folder.isFolder());
    CHECK(folder.name() == "Props");
    CHECK_FALSE(folder.hasComponent<rm::TransformComponent>());
    CHECK(folder.worldMatrix() == glm::mat4(1.0f));

    rm::GameObject crate = scene.createGameObject("Crate");
    CHECK_FALSE(crate.isFolder());
    crate.getTransform().position = {1.0f, 2.0f, 3.0f};
    REQUIRE(crate.setParent(folder));
    CHECK(crate.getTransform().position == glm::vec3(1.0f, 2.0f, 3.0f));
    CHECK(worldPosition(crate) == glm::vec3(1.0f, 2.0f, 3.0f));

    rm::GameObject inner = scene.createFolder("Inner");
    REQUIRE(inner.setParent(folder));
    CHECK_FALSE(inner.setParent(crate));
    CHECK(inner.parent() == folder);

    rm::GameObject lamp = scene.createGameObject("Lamp");
    REQUIRE(lamp.setParent(inner));
    REQUIRE(folder.children().size() == 2);
    CHECK(scene.rootObjects().size() == 1);

    scene.updateWorldTransforms();
    CHECK(crate.getComponent<rm::WorldTransformComponent>().matrix[3] == glm::vec4(1.0f, 2.0f, 3.0f, 1.0f));

    folder.destroy();
    CHECK(scene.objectCount() == 0);
}
