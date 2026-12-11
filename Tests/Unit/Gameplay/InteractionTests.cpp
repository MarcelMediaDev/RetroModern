// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Gameplay/InteractionTests.cpp
//  Description: Unit tests for interaction: the object the player looks at and may use, and the callbacks and
//               rm.interaction.target() scripts get for it.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Gameplay/Interaction.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/vec3.hpp>

#include <string>

namespace
{

constexpr float kStep = 1.0f / 60.0f;

// A floor, a player standing on it at the origin facing -Z (eyes about 2.1 m up), and a door 2 m in front of it that
// is 3 m tall, so the look ray from the eyes meets its face 1.9 m away.
struct Stage : rm::test::ScriptStage
{
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    rm::PhysicsWorld physics;
    rm::GameObject player;
    rm::GameObject door;

    explicit Stage(rm::PlayerView view = rm::PlayerView::FirstPerson)
    {
        rm::GameObject ground = scene.createGameObject("Ground");
        ground.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {40.0f, 0.5f, 40.0f}});
        player = scene.createGameObject("Player");
        player.getTransform().position = {0.0f, 0.5f, 0.0f};
        player.addComponent<rm::CharacterControllerComponent>();
        player.addComponent<rm::PlayerControllerComponent>(rm::PlayerControllerComponent{.view = view});
        rm::GameObject camera = scene.createGameObject("Camera");
        camera.addComponent<rm::CameraComponent>();
        camera.setParent(player, false);
        camera.getTransform().position = {0.0f, 1.6f, 0.0f};

        door = wall("Door", -2.0f);
        door.addComponent<rm::InteractableComponent>(rm::InteractableComponent{.prompt = "Open"});
    }

    // A slab across the way at `z`, 3 m tall and wide.
    rm::GameObject wall(const std::string& name, float z)
    {
        rm::GameObject object = scene.createGameObject(name);
        object.getTransform().position = {0.0f, 1.5f, z};
        object.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {3.0f, 3.0f, 0.2f}});
        return object;
    }

    // One frame as the game runs it: the players act, the world steps, and what the player may use is looked up.
    rm::InteractionTarget frame(const rm::PlayerInput& input = {})
    {
        rm::updatePlayerControllers(scene, physics, input, kStep);
        physics.step(scene, geometry, library, terrains, resources, kStep);
        return rm::findInteractionTarget(scene, physics);
    }

    rm::InteractableComponent& interactable() { return door.getComponent<rm::InteractableComponent>(); }
};

} // namespace

TEST_CASE("The player can use the Interactable it looks at, when it is close enough", "[gameplay][interaction]")
{
    Stage stage;
    const rm::InteractionTarget target = stage.frame();
    CHECK(target.object == stage.door.guid());
    CHECK(target.prompt == "Open");

    SECTION("not when the player looks away")
    {
        CHECK(stage.frame({.look = {600.0f, 0.0f}}).object == rm::Guid{}); // a quarter turn to the right
    }
    SECTION("not when it is farther than its Max Distance, and again when that grows")
    {
        stage.interactable().maxDistance = 1.5f;
        CHECK_FALSE(stage.frame().object.isValid());
        stage.interactable().maxDistance = 2.0f;
        CHECK(stage.frame().object == stage.door.guid());
        stage.door.getTransform().position.z = -6.0f; // 5.9 m away
        CHECK_FALSE(stage.frame().object.isValid());
        stage.interactable().maxDistance = 6.0f;
        CHECK(stage.frame().object == stage.door.guid());
    }
    SECTION("not when it is beyond the reach of the look ray, whatever its Max Distance")
    {
        stage.door.getTransform().position.z = -14.0f;
        stage.interactable().maxDistance = 10.0f;
        CHECK_FALSE(stage.frame().object.isValid());
    }
    SECTION("not when it is disabled or inactive")
    {
        stage.interactable().enabled = false;
        CHECK_FALSE(stage.frame().object.isValid());
        stage.interactable().enabled = true;
        CHECK(stage.frame().object == stage.door.guid());
        stage.door.setActive(false);
        CHECK_FALSE(stage.frame().object.isValid());
    }
    SECTION("a solid thing in front blocks it, and a trigger does not")
    {
        rm::GameObject trigger = stage.wall("Trigger", -1.0f);
        trigger.addComponent<rm::ColliderComponent>(
            rm::ColliderComponent{.size = {3.0f, 3.0f, 0.2f}, .isTrigger = true});
        CHECK(stage.frame().object == stage.door.guid());
        stage.wall("Crate", -1.0f);
        CHECK_FALSE(stage.frame().object.isValid());
    }
    SECTION("a solid thing in front that is itself an Interactable is the target instead")
    {
        rm::GameObject lever = stage.wall("Lever", -1.0f);
        lever.addComponent<rm::InteractableComponent>(rm::InteractableComponent{.prompt = "Pull"});
        const rm::InteractionTarget nearest = stage.frame();
        CHECK(nearest.object == lever.guid());
        CHECK(nearest.prompt == "Pull");
    }
    SECTION("a disabled Interactable hides what is behind it")
    {
        rm::GameObject lever = stage.wall("Lever", -1.0f);
        lever.addComponent<rm::InteractableComponent>(rm::InteractableComponent{.enabled = false});
        CHECK_FALSE(stage.frame().object.isValid());
    }
}

TEST_CASE("An Interactable is found through the collision of an object below it", "[gameplay][interaction]")
{
    Stage stage;
    stage.door.removeComponent<rm::ShapeComponent>();
    rm::GameObject panel = stage.wall("Panel", 0.0f);
    panel.setParent(stage.door, false);
    panel.getTransform().position = {0.0f, 0.0f, 0.0f};
    stage.door.getTransform().position = {0.0f, 1.5f, -2.0f};

    CHECK(stage.frame().object == stage.door.guid());
}

TEST_CASE("There is nothing to use without a player or when the ray hits nothing", "[gameplay][interaction]")
{
    Stage stage;
    SECTION("no player")
    {
        stage.player.removeComponent<rm::PlayerControllerComponent>();
        CHECK_FALSE(stage.frame().object.isValid());
    }
    SECTION("an empty sky")
    {
        stage.door.setActive(false);
        stage.frame({.look = {0.0f, -100000.0f}}); // looks straight up
        CHECK_FALSE(rm::findInteractionTarget(stage.scene, stage.physics).object.isValid());
    }
}

TEST_CASE("The eyes are the camera in first person and its pivot in third person", "[gameplay][interaction]")
{
    Stage first(rm::PlayerView::FirstPerson);
    first.frame();
    const glm::vec3 eyes = rm::playerEyes(first.player);
    CHECK(eyes.y == Catch::Approx(first.player.getTransform().position.y + 1.6f).margin(0.01f));
    CHECK(rm::playerLookDirection(first.player).z == Catch::Approx(-1.0f).margin(0.001f));

    Stage third(rm::PlayerView::ThirdPerson);
    third.player.getComponent<rm::PlayerControllerComponent>().cameraHeight = 1.2f;
    third.frame();
    CHECK(rm::playerEyes(third.player).y == Catch::Approx(third.player.getTransform().position.y + 1.2f).margin(0.01f));
}

TEST_CASE("Scripts hear when the player looks at an object and uses it", "[gameplay][interaction][scripting]")
{
    Stage stage;
    stage.write("door.lua", R"(
local M = {}
function M.onFocus(self) print("focus " .. self.gameObject.name) end
function M.onUnfocus(self) print("unfocus") end
function M.onInteract(self, who)
    print("use by " .. who.name)
    self.gameObject:setProperty("Interactable", "prompt", "Close")
end
return M
)");
    stage.write("watcher.lua", R"(
local M = {}
function M.onUpdate(self)
    local target = rm.interaction.target()
    print("target " .. (target and target.name or "none"))
end
return M
)");
    stage.door.addComponent<rm::ScriptComponent>(rm::ScriptComponent{.script = "Scripts/Lua/door.lua"});
    stage.object("Watcher", "watcher.lua");
    stage.physics.step(stage.scene, stage.geometry, stage.library, stage.terrains, stage.resources, kStep);
    stage.start({.physics = &stage.physics});

    // What the game does each frame: scripts, players, then who is looked at and what was used.
    const auto play = [&](bool use = false)
    {
        stage.world->update(kStep);
        const rm::InteractionTarget target = stage.frame();
        stage.world->setFocus(target.object);
        if (use && target.object.isValid())
        {
            stage.world->interact(target.object, rm::findPlayer(stage.scene).guid());
        }
        return target;
    };

    play(); // the door is made and started
    CHECK(stage.printed() == rm::test::Lines{"target none", "focus Door"});

    play();
    play(true);
    CHECK(stage.printed() ==
          rm::test::Lines{"target none", "focus Door", "target Door", "target Door", "use by Player"});
    CHECK(play().prompt == "Close"); // the script changed it
    CHECK(stage.interactable().prompt == "Close");

    stage.interactable().enabled = false;
    play();
    CHECK(stage.printed().back() == "unfocus");
    play();
    CHECK(stage.printed().back() == "target none");
    CHECK(stage.errors().empty());

    SECTION("an object without the callbacks, or without a script, is simply used")
    {
        stage.interactable().enabled = true;
        stage.door.getComponent<rm::ScriptComponent>().script.clear();
        stage.world->update(kStep); // the instance ends
        play(true);
        CHECK(stage.errors().empty());
    }
}
