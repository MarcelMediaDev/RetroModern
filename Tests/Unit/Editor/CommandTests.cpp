// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/CommandTests.cpp
//  Description: Unit tests for the undo/redo history and the scene edit commands.
// =====================================================================================================================

#include "Editor/Commands/Command.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <span>
#include <string>
#include <vector>

using rm::editor::CommandHistory;
using rm::editor::ComponentCommand;
using rm::editor::PropertyChange;
using rm::editor::SetPropertiesCommand;

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

std::unique_ptr<SetPropertiesCommand> setPosition(rm::Scene& scene, const rm::ComponentRegistry& registry,
                                                  const rm::Guid& id, glm::vec3 position)
{
    const glm::vec3 before = scene.findByGuid(id).getTransform().position;
    return std::make_unique<SetPropertiesCommand>(scene, registry, id, "Transform",
                                                  std::vector{PropertyChange{"position", before, position}});
}

} // namespace

TEST_CASE("Property changes undo and redo", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    const rm::Guid id = rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {}).guid();
    CommandHistory history;
    CHECK_FALSE(history.canUndo());

    history.execute(setPosition(scene, registry, id, {1.0f, 0.0f, 0.0f}));
    history.endEdit();
    history.execute(setPosition(scene, registry, id, {2.0f, 0.0f, 0.0f}));
    CHECK(scene.findByGuid(id).getTransform().position.x == 2.0f);
    CHECK(history.undoName() == "Change Position");

    history.undo();
    CHECK(scene.findByGuid(id).getTransform().position.x == 1.0f);
    REQUIRE(history.canRedo());
    history.undo();
    CHECK(scene.findByGuid(id).getTransform().position.x == 0.0f);
    CHECK_FALSE(history.canUndo());

    history.redo();
    CHECK(scene.findByGuid(id).getTransform().position.x == 1.0f);
    // A new command drops what could be redone.
    history.execute(setPosition(scene, registry, id, {5.0f, 0.0f, 0.0f}));
    CHECK_FALSE(history.canRedo());
}

TEST_CASE("The steps of one edit undo together", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    const rm::Guid id = rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {}).guid();
    CommandHistory history;

    history.endEdit();
    for (int step = 1; step <= 5; ++step)
    {
        history.execute(setPosition(scene, registry, id, {static_cast<float>(step), 0.0f, 0.0f}));
    }
    // A different property starts a new step even within the edit.
    const rm::editor::PropertyChange rename{"name", std::string("Cube"), std::string("Box")};
    history.execute(std::make_unique<SetPropertiesCommand>(scene, registry, id, "Metadata", std::vector{rename}));
    CHECK(history.undoName() == "Change Name");

    history.undo();
    CHECK(scene.findByGuid(id).name() == "Cube");
    CHECK(scene.findByGuid(id).getTransform().position.x == 5.0f);
    history.undo();
    CHECK(scene.findByGuid(id).getTransform().position.x == 0.0f);
    CHECK_FALSE(history.canUndo());
}

TEST_CASE("Created and deleted objects come back with their GUIDs and place", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject parent = rm::editor::createObject(scene, rm::editor::ObjectKind::Empty, {});
    for (const char* name : {"A", "B", "C"})
    {
        rm::GameObject child = scene.createGameObject(name);
        REQUIRE(child.setParent(parent));
    }
    const rm::Guid middle = parent.children()[1].guid();
    const std::string before = rm::serializeScene(scene, registry);
    CommandHistory history;

    history.execute(std::make_unique<rm::editor::DeleteObjectsCommand>(scene, registry, std::vector{middle}));
    CHECK_FALSE(scene.findByGuid(middle).isValid());
    CHECK(history.undoName() == "Delete B");
    history.undo();
    CHECK(rm::serializeScene(scene, registry) == before);
    history.redo();
    CHECK(scene.objectCount() == 3);

    rm::Scene scratch;
    const rm::Guid created = rm::editor::createObject(scratch, rm::editor::ObjectKind::Sphere, {}).guid();
    const std::string text = rm::serializeObjects(scratch, std::span(&created, 1), registry);
    history.execute(std::make_unique<rm::editor::CreateObjectsCommand>(scene, registry, text, "Create Sphere"));
    REQUIRE(scene.findByGuid(created).isValid());
    CHECK(scene.findByGuid(created).hasComponent<rm::MeshRendererComponent>());
    history.undo();
    CHECK_FALSE(scene.findByGuid(created).isValid());
    history.redo();
    CHECK(scene.findByGuid(created).isValid());
}

TEST_CASE("Removed components come back with their values", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject lamp = rm::editor::createObject(scene, rm::editor::ObjectKind::PointLight, {});
    lamp.getComponent<rm::LightComponent>().intensity = 42.0f;
    const rm::Guid id = lamp.guid();
    CommandHistory history;

    history.execute(std::make_unique<ComponentCommand>(scene, registry, id, "Light", ComponentCommand::Action::Remove));
    CHECK_FALSE(scene.findByGuid(id).hasComponent<rm::LightComponent>());
    CHECK(history.undoName() == "Remove Light");
    history.undo();
    REQUIRE(scene.findByGuid(id).hasComponent<rm::LightComponent>());
    CHECK(scene.findByGuid(id).getComponent<rm::LightComponent>().intensity == 42.0f);

    history.execute(std::make_unique<ComponentCommand>(scene, registry, id, "Camera", ComponentCommand::Action::Add));
    CHECK(scene.findByGuid(id).hasComponent<rm::CameraComponent>());
    history.undo();
    CHECK_FALSE(scene.findByGuid(id).hasComponent<rm::CameraComponent>());
}

TEST_CASE("The history knows whether the scene changed since it was saved", "[editor][commands]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    const rm::Guid id = rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {}).guid();
    CommandHistory history;
    CHECK_FALSE(history.isModified());

    history.execute(setPosition(scene, registry, id, {1.0f, 0.0f, 0.0f}));
    CHECK(history.isModified());
    history.undo();
    CHECK_FALSE(history.isModified());
    history.redo();
    CHECK(history.isModified());
    history.markSaved();
    CHECK_FALSE(history.isModified());

    // A step merged into the saved one changes the saved state without adding a command.
    history.execute(setPosition(scene, registry, id, {2.0f, 0.0f, 0.0f}));
    history.markSaved();
    history.execute(setPosition(scene, registry, id, {2.5f, 0.0f, 0.0f}));
    CHECK(history.isModified());
    history.endEdit();
    history.execute(setPosition(scene, registry, id, {2.0f, 0.0f, 0.0f}));
    history.markSaved();
    history.endEdit();

    // Undoing past the saved state and then doing something else makes it unreachable.
    history.undo();
    CHECK(history.isModified());
    history.execute(setPosition(scene, registry, id, {3.0f, 0.0f, 0.0f}));
    history.undo();
    CHECK(history.isModified());

    history.clear();
    CHECK_FALSE(history.isModified());
}

namespace
{

// A command that only counts how often it ran and claims to hold a given amount of memory.
class WeightedCommand final : public rm::editor::ICommand
{
public:
    WeightedCommand(std::size_t bytes, int& runs)
        : m_bytes(bytes)
        , m_runs(runs)
    {
    }

    [[nodiscard]] std::string name() const override { return "Weighted"; }
    [[nodiscard]] std::size_t memoryBytes() const override { return m_bytes; }
    void execute() override { ++m_runs; }
    void undo() override { --m_runs; }

private:
    std::size_t m_bytes;
    int& m_runs;
};

} // namespace

TEST_CASE("The history drops the oldest steps when it holds too much memory", "[editor][commands]")
{
    int runs = 0;
    CommandHistory history;
    history.setMemoryBudget(1000);
    for (int step = 0; step < 5; ++step)
    {
        history.execute(std::make_unique<WeightedCommand>(300, runs));
        history.endEdit();
    }
    CHECK(runs == 5);
    CHECK(history.undoStepCount() == 3);
    CHECK(history.memoryBytes() == 900);

    // The newest step is kept even when it alone is over the budget.
    history.execute(std::make_unique<WeightedCommand>(5000, runs));
    CHECK(history.undoStepCount() == 1);
    history.undo();
    CHECK(runs == 5);
    CHECK_FALSE(history.canUndo());

    // A smaller budget trims at once; ordinary commands count a small constant each.
    CommandHistory small;
    for (int step = 0; step < 10; ++step)
    {
        small.execute(std::make_unique<WeightedCommand>(100, runs));
        small.endEdit();
    }
    small.setMemoryBudget(450);
    CHECK(small.undoStepCount() == 4);
    CHECK(CommandHistory::kDefaultMemoryBudget == std::size_t{256} * 1024 * 1024);

    // Dropping a step that held the saved state makes it unreachable.
    CommandHistory saved;
    saved.setMemoryBudget(250);
    saved.execute(std::make_unique<WeightedCommand>(100, runs));
    saved.markSaved();
    saved.endEdit();
    saved.execute(std::make_unique<WeightedCommand>(100, runs));
    saved.endEdit();
    CHECK(saved.undoStepCount() == 2);
    saved.execute(std::make_unique<WeightedCommand>(100, runs));
    CHECK(saved.undoStepCount() == 2);
    CHECK(saved.isModified());
}
