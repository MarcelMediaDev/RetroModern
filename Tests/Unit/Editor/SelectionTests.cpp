// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/SelectionTests.cpp
//  Description: Unit tests for multi-selection and the operations on it: grouped commands, deleting several objects
//               and duplicating.
// =====================================================================================================================

#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Scene/Duplicate.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/Scene/Selection.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <vector>

using rm::editor::CommandGroup;
using rm::editor::CommandHistory;
using rm::editor::ICommand;
using rm::editor::PropertyChange;
using rm::editor::Selection;
using rm::editor::SetPropertiesCommand;

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

std::unique_ptr<ICommand> moveAll(rm::Scene& scene, const rm::ComponentRegistry& registry,
                                  const std::vector<rm::Guid>& ids, float x)
{
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const rm::Guid& id : ids)
    {
        const glm::vec3 before = scene.findByGuid(id).getTransform().position;
        commands.push_back(std::make_unique<SetPropertiesCommand>(
            scene, registry, id, "Transform", std::vector{PropertyChange{"position", before, glm::vec3(x, 0, 0)}}));
    }
    return std::make_unique<CommandGroup>("Move", std::move(commands));
}

} // namespace

TEST_CASE("The selection keeps its order and the last object is active", "[editor][selection]")
{
    const rm::Guid a = rm::Guid::generate();
    const rm::Guid b = rm::Guid::generate();
    const rm::Guid c = rm::Guid::generate();
    Selection selection;
    CHECK(selection.empty());
    CHECK_FALSE(selection.object().isValid());

    selection.select(a);
    selection.add(b);
    selection.add(c);
    CHECK(selection.count() == 3);
    CHECK(selection.object() == c);

    selection.add(a); // already selected: becomes the active one
    CHECK(selection.count() == 3);
    CHECK(selection.object() == a);

    selection.toggle(a);
    CHECK_FALSE(selection.isSelected(a));
    CHECK(selection.object() == c);
    selection.toggle(a);
    CHECK(selection.isSelected(a));

    selection.select(b);
    CHECK(selection.count() == 1);
    CHECK(selection.object() == b);

    const std::vector<rm::Guid> list{a, rm::Guid(), a, c};
    selection.set(list);
    CHECK(selection.count() == 2);
    CHECK(selection.object() == c);
}

TEST_CASE("Selected roots skip objects inside other selected objects", "[editor][selection]")
{
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject child = scene.createGameObject("Child");
    REQUIRE(child.setParent(parent));
    rm::GameObject grandchild = scene.createGameObject("Grandchild");
    REQUIRE(grandchild.setParent(child));
    const rm::GameObject other = scene.createGameObject("Other");

    Selection selection;
    const std::vector<rm::Guid> list{grandchild.guid(), other.guid(), rm::Guid::generate(), parent.guid()};
    selection.set(list);
    CHECK(rm::editor::selectedRoots(scene, selection) == std::vector{other.guid(), parent.guid()});
}

TEST_CASE("A command group undoes as one step and merges during a drag", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    const std::vector<rm::Guid> ids{rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {}).guid(),
                                    rm::editor::createObject(scene, rm::editor::ObjectKind::Sphere, {}).guid()};
    CommandHistory history;

    history.endEdit();
    history.execute(moveAll(scene, registry, ids, 1.0f));
    history.execute(moveAll(scene, registry, ids, 2.0f));
    // A group over other objects is a separate step.
    history.execute(moveAll(scene, registry, {ids[0]}, 3.0f));
    CHECK(scene.findByGuid(ids[0]).getTransform().position.x == 3.0f);

    history.undo();
    CHECK(scene.findByGuid(ids[0]).getTransform().position.x == 2.0f);
    CHECK(scene.findByGuid(ids[1]).getTransform().position.x == 2.0f);
    history.undo();
    CHECK(scene.findByGuid(ids[0]).getTransform().position.x == 0.0f);
    CHECK(scene.findByGuid(ids[1]).getTransform().position.x == 0.0f);
    CHECK_FALSE(history.canUndo());
    history.redo();
    CHECK(scene.findByGuid(ids[1]).getTransform().position.x == 2.0f);
}

TEST_CASE("Deleting several objects restores all of them in their places", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    for (const char* name : {"A", "B", "C", "D"})
    {
        rm::GameObject child = scene.createGameObject(name);
        REQUIRE(child.setParent(parent));
    }
    scene.createGameObject("Root");
    const std::vector<rm::GameObject> children = parent.children();
    const std::string before = rm::serializeScene(scene, registry);
    CommandHistory history;

    // Selected out of order and under different parents.
    history.execute(std::make_unique<rm::editor::DeleteObjectsCommand>(
        scene, registry,
        std::vector{children[3].guid(), children[0].guid(), scene.rootObjects()[1], children[2].guid()}));
    CHECK(history.undoName() == "Delete 4 Objects");
    CHECK(scene.objectCount() == 2);
    history.undo();
    CHECK(rm::serializeScene(scene, registry) == before);
    history.redo();
    CHECK(scene.objectCount() == 2);
}

TEST_CASE("Duplicates get new GUIDs, keep their parent and point to each other", "[editor][selection]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    rm::GameObject box = rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {2.0f, 0.0f, 0.0f});
    REQUIRE(box.setParent(parent));
    rm::GameObject lid = scene.createGameObject("Lid");
    REQUIRE(lid.setParent(box));
    const rm::Guid boxId = box.guid();
    const rm::Guid lidId = lid.guid();

    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    const rm::editor::DuplicatedObjects copies =
        rm::editor::duplicateObjects(scene, std::vector{boxId}, registry, library, terrains);
    REQUIRE(copies.roots.size() == 1);
    CHECK(copies.roots[0] != boxId);
    CommandHistory history;
    history.execute(std::make_unique<rm::editor::CreateObjectsCommand>(scene, registry, copies.text, "Duplicate"));

    const rm::GameObject copy = scene.findByGuid(copies.roots[0]);
    REQUIRE(copy.isValid());
    CHECK(copy.name() == "Cube");
    CHECK(copy.parent() == scene.findByGuid(parent.guid()));
    CHECK(copy.getTransform().position == scene.findByGuid(boxId).getTransform().position);
    REQUIRE(copy.children().size() == 1);
    CHECK(copy.children()[0].name() == "Lid");
    CHECK(copy.children()[0].guid() != lidId);
    CHECK(scene.findByGuid(lidId).parent().guid() == boxId);
    CHECK(scene.objectCount() == 5);

    history.undo();
    CHECK(scene.objectCount() == 3);
}
