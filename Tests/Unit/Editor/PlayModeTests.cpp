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
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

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
    REQUIRE(play.start(scene, registry, showcase, resources, rm::AudioOutput::None));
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
    REQUIRE(play.start(scene, registry, showcase, resources, rm::AudioOutput::None));
    play.update(0.25f);
    const glm::quat first = play.scene().findByGuid(cube).getTransform().rotation;
    play.setPaused(true);
    CHECK(play.isPaused());
    play.update(0.25f);
    CHECK(play.scene().findByGuid(cube).getTransform().rotation == first);
    play.stop();
    CHECK_FALSE(play.isPaused());

    REQUIRE(play.start(scene, registry, showcase, resources, rm::AudioOutput::None));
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
