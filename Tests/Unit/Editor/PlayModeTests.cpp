// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/PlayModeTests.cpp
//  Description: Unit tests for play-in-editor: the copy matches the edited scene, the game runs only on the copy,
//               and stopping leaves the edited scene as it was.
// =====================================================================================================================

#include "Editor/Application/PlayMode.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Input/InputState.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

using rm::editor::PlayMode;

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

rm::GameObject findRoot(rm::Scene& scene, const std::string& name)
{
    for (const rm::Guid& root : scene.rootObjects())
    {
        if (rm::GameObject object = scene.findByGuid(root); object.name() == name)
        {
            return object;
        }
    }
    return {};
}

} // namespace

TEST_CASE("Playing runs the game on a copy and stopping discards it", "[editor][play]")
{
    rm::test::LogCapture log;
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::ShowcaseScene showcase;
    showcase.create(scene);
    const std::string before = rm::serializeScene(scene, registry);
    const rm::GameObject editedCube = findRoot(scene, "Cube");
    REQUIRE(editedCube.isValid());

    const rm::ResourceRegistry resources;
    PlayMode play;
    CHECK_FALSE(play.isPlaying());
    REQUIRE(play.start(scene, registry, showcase, resources, {}, rm::AudioOutput::None));
    REQUIRE(play.isPlaying());
    rm::Scene& copy = play.scene();
    CHECK(&copy != &scene);
    CHECK(rm::serializeScene(copy, registry) == before);
    const rm::GameObject playedCube = copy.findByGuid(editedCube.guid());
    REQUIRE(playedCube.isValid());

    play.update(0.5f);
    CHECK(playedCube.getTransform().rotation != editedCube.getTransform().rotation);
    CHECK(rm::serializeScene(scene, registry) == before);

    play.stop();
    CHECK_FALSE(play.isPlaying());
    CHECK(rm::serializeScene(scene, registry) == before);
}

TEST_CASE("Each play session starts from the beginning and can be paused", "[editor][play]")
{
    rm::test::LogCapture log;
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::ShowcaseScene showcase;
    showcase.create(scene);
    const rm::Guid cube = findRoot(scene, "Cube").guid();

    const rm::ResourceRegistry resources;
    PlayMode play;
    REQUIRE(play.start(scene, registry, showcase, resources, {}, rm::AudioOutput::None));
    play.update(0.25f);
    const glm::quat first = play.scene().findByGuid(cube).getTransform().rotation;
    play.setPaused(true);
    CHECK(play.isPaused());
    play.update(0.25f);
    CHECK(play.scene().findByGuid(cube).getTransform().rotation == first);
    play.stop();
    CHECK_FALSE(play.isPaused());

    REQUIRE(play.start(scene, registry, showcase, resources, {}, rm::AudioOutput::None));
    CHECK_FALSE(play.isPaused());
    play.update(0.25f);
    CHECK(play.scene().findByGuid(cube).getTransform().rotation == first);
}

TEST_CASE("Pausing does nothing while not playing", "[editor][play]")
{
    PlayMode play;
    play.setPaused(true);
    CHECK_FALSE(play.isPaused());
}
TEST_CASE("Scripts run on the play copy only and end when playing stops", "[editor][play][scripting]")
{
    rm::test::LogCapture log;
    const rm::test::TemporaryDirectory project;
    std::filesystem::create_directories(project.path() / "Scripts" / "Lua");
    std::ofstream(project.path() / "Scripts" / "Lua" / "rise.lua") << "local S = {}\n"
                                                                      "function S:onUpdate(dt)\n"
                                                                      "    local t = self.gameObject:getTransform()\n"
                                                                      "    t.position = t.position + Vec3(0, dt, 0)\n"
                                                                      "end\n"
                                                                      "function S:onDestroy() print('stopped') end\n"
                                                                      "return S\n";

    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject lift = scene.createGameObject("Lift");
    lift.addComponent<rm::ScriptComponent>(rm::ScriptComponent{.script = "Scripts/Lua/rise.lua"});
    const std::string before = rm::serializeScene(scene, registry);

    const rm::ResourceRegistry resources;
    const rm::ShowcaseScene showcase;
    PlayMode play;
    REQUIRE(play.start(scene, registry, showcase, resources, project.path(), rm::AudioOutput::None));
    play.update(0.5f);
    play.update(0.5f);
    CHECK(play.scene().findByGuid(lift.guid()).getTransform().position.y == Catch::Approx(1.0f));
    CHECK(lift.getTransform().position.y == 0.0f);

    play.setPaused(true);
    play.update(0.5f);
    CHECK(play.scene().findByGuid(lift.guid()).getTransform().position.y == Catch::Approx(1.0f));

    play.stop();
    CHECK(rm::serializeScene(scene, registry) == before);
    CHECK(std::ranges::any_of(log.messages, [](const rm::test::CapturedMessage& message)
                              { return message.category == "Script" && message.text == "stopped"; }));
}

TEST_CASE("Playing without a project reports the missing script and keeps playing", "[editor][play][scripting]")
{
    rm::test::LogCapture log;
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    scene.createGameObject("Lift").addComponent<rm::ScriptComponent>(
        rm::ScriptComponent{.script = "Scripts/Lua/rise.lua"});
    const rm::ResourceRegistry resources;
    const rm::ShowcaseScene showcase;
    PlayMode play;
    REQUIRE(play.start(scene, registry, showcase, resources, {}, rm::AudioOutput::None));
    play.update(0.5f);
    CHECK(play.isPlaying());
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 1);
}

TEST_CASE("Scripts of the play copy read the keys and hear the physics", "[editor][play][scripting]")
{
    rm::test::LogCapture log;
    const rm::test::TemporaryDirectory project;
    std::filesystem::create_directories(project.path() / "Scripts" / "Lua");
    std::ofstream(project.path() / "Scripts" / "Lua" / "crate.lua")
        << "local S = {}\n"
           "function S:onUpdate(dt) if rm.input.isKeyDown('Space') then print('space') end end\n"
           "function S:onCollisionEnter(other) print('landed on ' .. other.name) end\n"
           "return S\n";

    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject ground = scene.createGameObject("Ground");
    ground.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 8.0f}});
    rm::GameObject crate = scene.createGameObject("Crate");
    crate.getTransform().position = {0.0f, 2.0f, 0.0f};
    crate.addComponent<rm::ColliderComponent>();
    crate.addComponent<rm::RigidBodyComponent>();
    crate.addComponent<rm::ScriptComponent>(rm::ScriptComponent{.script = "Scripts/Lua/crate.lua"});

    const rm::ResourceRegistry resources;
    const rm::ShowcaseScene showcase;
    PlayMode play;
    REQUIRE(play.start(scene, registry, showcase, resources, project.path(), rm::AudioOutput::None));
    CHECK(play.wantsInput());
    CHECK_FALSE(play.hasPlayer());

    const rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    const rm::geometry::TerrainLibrary terrains;
    rm::InputState keys;
    keys.setKey(rm::Key::Space, true);
    for (int frame = 0; frame < 180; ++frame)
    {
        play.update(1.0f / 60.0f, {}, frame == 0 ? &keys : nullptr);
        play.fixedUpdate(1.0f / 60.0f, geometry, library, terrains, resources);
    }
    const auto printed = [&log](const std::string& text)
    {
        return std::ranges::count_if(log.messages, [&text](const rm::test::CapturedMessage& message)
                                     { return message.category == "Script" && message.text == text; });
    };
    CHECK(printed("space") == 1);
    CHECK(printed("landed on Ground") == 1);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("E uses the object the player looks at and its prompt is offered", "[editor][play][interaction]")
{
    rm::test::LogCapture log;
    const rm::test::TemporaryDirectory project;
    std::filesystem::create_directories(project.path() / "Scripts" / "Lua");
    std::ofstream(project.path() / "Scripts" / "Lua" / "door.lua")
        << "local S = {}\n"
           "function S:onInteract(who) print('used by ' .. who.name) end\n"
           "return S\n";

    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject ground = scene.createGameObject("Ground");
    ground.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {20.0f, 0.5f, 20.0f}});
    rm::GameObject player = scene.createGameObject("Player");
    player.getTransform().position = {0.0f, 0.5f, 0.0f};
    player.addComponent<rm::CharacterControllerComponent>();
    player.addComponent<rm::PlayerControllerComponent>();
    rm::GameObject camera = scene.createGameObject("Camera");
    camera.addComponent<rm::CameraComponent>();
    camera.setParent(player, false);
    camera.getTransform().position = {0.0f, 1.6f, 0.0f};
    rm::GameObject door = scene.createGameObject("Door");
    door.getTransform().position = {0.0f, 1.5f, -2.0f};
    door.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {3.0f, 3.0f, 0.2f}});
    door.addComponent<rm::InteractableComponent>(rm::InteractableComponent{.prompt = "Open"});
    door.addComponent<rm::ScriptComponent>(rm::ScriptComponent{.script = "Scripts/Lua/door.lua"});

    const rm::ResourceRegistry resources;
    const rm::ShowcaseScene showcase;
    PlayMode play;
    REQUIRE(play.start(scene, registry, showcase, resources, project.path(), rm::AudioOutput::None));
    CHECK(play.interactionPrompt().empty());

    const rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    const rm::geometry::TerrainLibrary terrains;
    const auto frame = [&](const rm::InputState* keys)
    {
        play.update(1.0f / 60.0f, {}, keys);
        play.fixedUpdate(1.0f / 60.0f, geometry, library, terrains, resources);
    };
    const auto used = [&log]
    {
        return std::ranges::count_if(log.messages, [](const rm::test::CapturedMessage& message)
                                     { return message.category == "Script" && message.text == "used by Player"; });
    };

    for (int step = 0; step < 10; ++step)
    {
        frame(nullptr);
    }
    CHECK(play.interactionPrompt() == "Open");
    CHECK(used() == 0); // looking is not using

    rm::InputState keys;
    keys.setKey(rm::Key::E, true);
    frame(&keys);
    CHECK(used() == 1);
    frame(nullptr); // no keys given (the mouse is not taken), so E does nothing
    CHECK(used() == 1);

    // Nothing is offered once the game is over.
    play.stop();
    CHECK(play.interactionPrompt().empty());
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}
TEST_CASE("Reloading scripts runs their changed files while the game goes on", "[editor][play][scripting]")
{
    rm::test::LogCapture log;
    const rm::test::TemporaryDirectory project;
    std::filesystem::create_directories(project.path() / "Scripts" / "Lua");
    const auto write = [&project](const std::string& version)
    {
        std::ofstream(project.path() / "Scripts" / "Lua" / "greet.lua") << "local S = {}\n"
                                                                           "function S:onStart() print('start "
                                                                        << version
                                                                        << "') end\n"
                                                                           "function S:onDestroy() print('end "
                                                                        << version
                                                                        << "') end\n"
                                                                           "return S\n";
    };
    write("one");

    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject greeter = scene.createGameObject("Greeter");
    greeter.addComponent<rm::ScriptComponent>(rm::ScriptComponent{.script = "Scripts/Lua/greet.lua"});

    const rm::ResourceRegistry resources;
    const rm::ShowcaseScene showcase;
    PlayMode play;
    play.reloadScripts(); // nothing happens while not playing
    REQUIRE(play.start(scene, registry, showcase, resources, project.path(), rm::AudioOutput::None));
    play.update(0.1f);
    play.scene().findByGuid(greeter.guid()).getTransform().position = {0.0f, 5.0f, 0.0f};

    write("two");
    play.reloadScripts();
    play.update(0.1f);

    std::vector<std::string> printed;
    for (const rm::test::CapturedMessage& message : log.messages)
    {
        if (message.category == "Script")
        {
            printed.push_back(message.text);
        }
    }
    CHECK(printed == std::vector<std::string>{"start one", "end one", "start two"});
    CHECK(play.scene().findByGuid(greeter.guid()).getTransform().position.y == 5.0f);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}