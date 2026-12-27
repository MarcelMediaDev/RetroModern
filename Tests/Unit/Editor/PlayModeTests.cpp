// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/PlayModeTests.cpp
//  Description: Unit tests for play-in-editor: the copy matches the edited scene, the game runs only on the copy,
//               and stopping leaves the edited scene as it was.
// =====================================================================================================================

#include "Engine/UI/WorldScreens.h"
#include "Editor/Application/EditorContext.h"
#include "Editor/Application/PlayMode.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Input/InputState.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestSounds.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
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

rm::GameObject child(const rm::GameObject& parent, const char* name)
{
    CAPTURE(name);
    REQUIRE(parent.isValid());
    const auto children = parent.children();
    const auto found = std::ranges::find_if(children, [name](const auto& item) { return item.name() == name; });
    REQUIRE(found != children.end());
    return *found;
}

} // namespace

TEST_CASE("Play registers manual audio sources before onStart on entry and scene changes", "[editor][play][audio]")
{
    const rm::test::TemporaryDirectory project;
    std::filesystem::create_directories(project.path() / "Scripts/Lua");
    std::filesystem::create_directories(project.path() / "Scenes");
    std::ofstream(project.path() / "Scripts/Lua/Cue.lua") << R"(
        local Cue = {}
        function Cue:onStart()
            rm.audio.play(self.gameObject)
            if rm.audio.isPlaying(self.gameObject) then
                self.gameObject:getTransform().position = Vec3(1 + rm.scene.arrival(), 0, 0)
            end
            if rm.scene.arrival() == 0 then assert(rm.scene.requestLoad("Scenes/Replay.rmscene", 1)) end
        end
        return Cue
    )";
    const auto registry = makeRegistry();
    rm::ResourceRegistry resources;
    rm::Scene scene;
    auto actor = scene.createGameObject("Music");
    auto& source = actor.addComponent<rm::AudioSourceComponent>();
    source.sound = rm::test::addTone(resources, project.path(), "tone.wav", 1.0);
    source.playOnStart = false;
    actor.addComponent<rm::ScriptComponent>().script = "Scripts/Lua/Cue.lua";
    REQUIRE(rm::saveScene(project.path() / "Scenes/Replay.rmscene", scene, registry));
    PlayMode play;
    REQUIRE(play.start(scene, registry, rm::ShowcaseScene{}, resources, project.path(), rm::AudioOutput::None));
    CHECK_FALSE(play.update(0.016f).has_value());
    CHECK(findRoot(play.scene(), "Music").getTransform().position.x == 1.0f);
    const auto ready = play.update(0.016f);
    REQUIRE(ready.has_value());
    CHECK(findRoot(play.scene(), "Music").getTransform().position.x == 2.0f);
    CHECK_FALSE(play.update(0.016f).has_value());
}

TEST_CASE("Scene View tracks the Heaven camera during play and pause without a player", "[editor][play][tnrf]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    rm::editor::EditorContext context;
    REQUIRE(rm::loadScene(project / "Scenes/Heaven.rmscene", context.components, context.scene));
    CHECK_FALSE(context.gameCullingToggle());
    REQUIRE(context.play.start(context.scene, context.components, rm::ShowcaseScene{}, context.resources, project,
                               rm::AudioOutput::None));
    REQUIRE(context.gameCullingToggle());
    const auto camera = findRoot(context.activeScene(), "The last bus");
    REQUIRE(camera.isValid());
    rm::FrameView frame;
    const auto step = [&](float seconds)
    {
        context.play.update(seconds);
        const auto& transform = camera.getTransform();
        frame.camera.position = transform.position;
        frame.camera.rotation = transform.rotation;
        frame.camera.verticalFov = camera.getComponent<rm::CameraComponent>().verticalFov;
        context.prepareSceneView(frame, true);
        CHECK(frame.camera.position == context.camera.camera().position);
    };
    step(0.0f);
    step(9.0f);
    REQUIRE(frame.cullingViewProjection);
    const auto establishing = *frame.cullingViewProjection;
    step(17.0f);
    REQUIRE(frame.cullingViewProjection);
    CHECK(*frame.cullingViewProjection != establishing);
    const auto lottery = *frame.cullingViewProjection;
    context.play.setPaused(true);
    step(8.0f);
    REQUIRE(frame.cullingViewProjection);
    CHECK(*frame.cullingViewProjection == lottery);
    context.gameCullingToggle() = false;
    step(0.0f);
    CHECK_FALSE(frame.cullingViewProjection);
    context.play.stop();
    CHECK_FALSE(context.gameCullingToggle());
}

TEST_CASE("Each opening location has a visible edit pose and can play or skip independently", "[editor][play][tnrf]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    rm::test::LogCapture log;
    struct Shot
    {
        const char* file;
        const char* set;
        bool grouped;
    };
    for (const Shot& shot : {Shot{"Heaven", "The pearly gates", false}, Shot{"Severn", "Severn at dusk", false},
                             Shot{"Foregate", "Foregate Street", false}, Shot{"KingCharlesHouse", "King Charles House", true},
                             Shot{"Blackpole", "Blackpole Retail Park", true}, Shot{"DiglisBasin", "Diglis Basin", true},
                             Shot{"JohnGregoryCourt", "John Gregory Court", true}})
    {
        CAPTURE(shot.file);
        rm::Scene scene;
        REQUIRE(rm::loadScene(project / "Scenes" / (std::string(shot.file) + ".rmscene"), registry, scene));
        const auto set = shot.grouped ? child(findRoot(scene, "Location"), shot.set) : findRoot(scene, shot.set);
        REQUIRE(set.isValid());
        REQUIRE(set.isActiveInHierarchy());
        CHECK_FALSE(child(findRoot(scene, "Adventure typography"), "flare").isActiveInHierarchy());
        if (std::string_view(shot.file) == "Heaven")
        {
            CHECK(set.getTransform().position.y == 0.0f);
            CHECK(child(set, "Celestial lottery machine").isActiveInHierarchy());
            CHECK_FALSE(findRoot(scene, "Foregate Street").isValid());
        }
        PlayMode play;
        REQUIRE(play.start(scene, registry, rm::ShowcaseScene{}, resources, project, rm::AudioOutput::None));
        play.update(0.0f);
        play.update(0.1f);
        rm::InputState input;
        input.beginFrame();
        input.setKey(rm::Key::Enter, true);
        play.update(0.05f, {}, &input);
        play.update(0.05f);
        REQUIRE(findRoot(play.scene(), "The Draw").isValid());
        play.stop();
        CHECK(set.isActiveInHierarchy());
    }
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Worcester respects live editor presets and saved scene choices during smooth rendering", "[editor][play][tnrf]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Heaven.rmscene", registry, scene));
    scene.environment().renderPreset.clear();
    const auto* wide = rm::findRenderPreset("PS1 Widescreen");
    REQUIRE(wide);
    PlayMode play;
    REQUIRE(play.start(scene, registry, rm::ShowcaseScene{}, resources, project, rm::AudioOutput::None));
    play.update(0.0f);
    auto settings = wide->settings();
    play.applyPresentation(settings);
    CHECK(settings.internalHeight == 360);
    CHECK(settings.colorBitsPerChannel == 5);
    CHECK(settings.dithering);
    CHECK(settings.cinematicStrength > 0.0f);
    CHECK_FALSE(settings.shadows);
    play.update(25.0f);
    settings = rm::modernLowPolyPreset();
    play.applyPresentation(settings);
    CHECK(settings.internalHeight == 0);
    CHECK_FALSE(settings.dithering);
    settings = wide->settings();
    play.applyPresentation(settings);
    CHECK(settings.internalHeight == 360);
    CHECK(settings.affineTextureMapping == 0.0f);
    play.stop();

    scene.environment().renderPreset = wide->name;
    REQUIRE(play.start(scene, registry, rm::ShowcaseScene{}, resources, project, rm::AudioOutput::None));
    play.update(0.0f);
    settings = rm::modernLowPolyPreset();
    settings.debugView = rm::DebugView::Depth;
    play.applyPresentation(settings);
    CHECK(settings.internalHeight == 360);
    CHECK(settings.aspectRatio == 16.0f / 9.0f);
    CHECK(settings.debugView == rm::DebugView::Depth);
    play.stop();
}

TEST_CASE("The lottery lever changes the draw animation without moving the prize cue", "[tnrf][scripting][input]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    struct Draw
    {
        glm::quat lever;
        glm::quat drum;
    };
    const auto sample = [&](const rm::InputState& input)
    {
        rm::Scene scene;
        REQUIRE(rm::loadScene(project / "Scenes/Heaven.rmscene", registry, scene));
        rm::AudioWorld audio(resources, rm::AudioOutput::None);
        rm::ScriptWorld scripts(scene, registry, project,
                                rm::ScriptServices{.audio = &audio, .allowSceneRequests = true});
        scripts.update(0.0f);
        const auto hall = findRoot(scene, "The pearly gates");
        const auto machine = child(hall, "Celestial lottery machine");
        const auto lever = child(machine, "Draw lever");
        const auto drum = child(machine, "Rotating brass drum");
        const auto ball = child(hall, "The golden ball");
        // Pull at 36s, sample the motion at 36.2s, then straddle the 40s reveal.
        scripts.update(35.95f);
        scripts.update(0.05f, &input);
        scripts.update(0.2f);
        REQUIRE(lever.isActive());
        const Draw draw{lever.getTransform().rotation, drum.getTransform().rotation};
        scripts.update(3.75f);
        CHECK_FALSE(ball.isActive());
        scripts.update(0.1f);
        CHECK(ball.isActive());
        CHECK(scripts.takeSceneRequest().empty());
        return draw;
    };
    const auto unattended = sample(rm::InputState{});
    for (const bool useController : {false, true})
    {
        CAPTURE(useController);
        rm::InputState input;
        input.beginFrame();
        input.setGamepadConnected(useController);
        input.setGamepadButton(rm::GamepadButton::West, useController);
        input.setKey(rm::Key::E, !useController);
        const auto played = sample(input);
        CHECK(std::abs(glm::dot(unattended.lever, played.lever)) < 0.97f);
        CHECK(std::abs(glm::dot(unattended.drum, played.drum)) < 0.99f);
    }
}

TEST_CASE("Heaven stages the lottery, sends the courier through the gates and loads the Severn",
          "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Heaven.rmscene", registry, scene));
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::test::TemporaryDirectory saves;
    rm::ScriptWorld scripts(scene, registry, project,
                            rm::ScriptServices{.audio = &audio, .allowSceneRequests = true, .arrival = 22,
                                               .saveDirectory = saves.path()});
    scripts.update(0.0f);
    CHECK_FALSE(findRoot(scene, "Severn at dusk").isValid());
    const auto angel = findRoot(scene, "The night shift");
    const auto gate = findRoot(scene, "The pearly gates");
    const auto quotation = findRoot(scene, "Einstein quotation");
    const auto department = child(gate, "Heaven - Department of Divine Affairs");
    const auto welcome = child(gate, "Welcome, everyone, to the Divine Lottery!");
    const auto reply = child(gate, "He wrote the book.");
    const auto machine = child(gate, "Celestial lottery machine");
    const auto ball = child(gate, "The golden ball");
    const auto book = child(gate, "Book of judgement");
    const auto article = child(gate, "Article I");
    const auto law = child(article, "The first rule");
    const auto binding = child(gate, "Binding");
    const auto assistant = child(gate, "Assistant");
    const auto message = child(gate, "From the Almighty");
    const auto decree = child(gate, "The decree");
    const auto lamp = child(gate, "Lamp");
    const auto indicator = child(lamp, "Do not disturb");
    const auto doors = child(gate, "Gates of Heaven");
    for (const auto& text : {department, welcome, reply, law, indicator})
    {
        REQUIRE(text.hasComponent<rm::MeshRendererComponent>());
        CHECK_FALSE(text.hasComponent<rm::UiTextComponent>());
    }
    float elapsed = 0.0f;
    const auto advanceTo = [&](float seconds)
    {
        CAPTURE(seconds);
        REQUIRE(seconds > elapsed);
        scripts.update(seconds - elapsed);
        elapsed = seconds;
        if (seconds >= 7.0f && seconds < 116.0f)
        {
            // The gates pivot behind the drum. The corridor light is already on at the first cut.
            CHECK(doors.getTransform().position.z == Catch::Approx(-9.86f).margin(0.001f));
            CHECK(lamp.isActive());
            CHECK(indicator.isActive());
        }
    };
    advanceTo(3.0f);
    REQUIRE(quotation.isActive());
    CHECK(quotation.hasComponent<rm::MeshRendererComponent>());
    CHECK_FALSE(gate.isActive());
    CHECK_FALSE(angel.isActive());
    advanceTo(11.0f);
    CHECK_FALSE(quotation.isActive());
    REQUIRE(gate.isActive());
    CHECK_FALSE(angel.isActive());
    CHECK(department.isActive());
    CHECK_FALSE(welcome.isActive());
    CHECK_FALSE(reply.isActive());
    REQUIRE(machine.isActive());
    advanceTo(20.0f);
    const auto closed = doors.getTransform().rotation;
    advanceTo(24.0f);
    CHECK(welcome.isActive());
    CHECK_FALSE(ball.isActive());
    advanceTo(32.0f);
    CHECK_FALSE(welcome.isActive());
    const auto drum = child(machine, "Rotating brass drum");
    REQUIRE(machine.isActive());
    REQUIRE(drum.isActive());
    const auto rotation = drum.getTransform().rotation;
    advanceTo(33.0f);
    CHECK(std::abs(glm::dot(closed, doors.getTransform().rotation)) < 0.97f);
    CHECK(std::abs(glm::dot(rotation, drum.getTransform().rotation)) < 0.99f);
    advanceTo(37.0f);
    CHECK(std::abs(glm::dot(closed, doors.getTransform().rotation)) > 0.999f);
    CHECK_FALSE(ball.isActive());
    advanceTo(41.0f);
    CHECK(ball.isActive());
    CHECK_FALSE(book.isActive());
    advanceTo(49.0f);
    CHECK(assistant.isActive());
    CHECK_FALSE(book.isActive());
    REQUIRE(binding.hasComponent<rm::MeshRendererComponent>());
    for (const float seconds : {57.5f, 63.0f, 70.5f, 74.75f})
    {
        CAPTURE(seconds);
        advanceTo(seconds);
        CHECK(book.isActive());
        CHECK(binding.isActive());
        CHECK(article.isActive());
        CHECK(law.isActive());
        CHECK(assistant.isActive());
    }
    CHECK_FALSE(message.isActive());
    advanceTo(76.0f);
    CHECK_FALSE(book.isActive());
    CHECK_FALSE(article.isActive());
    CHECK_FALSE(binding.isActive());
    advanceTo(87.0f);
    CHECK(message.isActive());
    CHECK_FALSE(decree.isActive());
    CHECK_FALSE(reply.isActive());
    advanceTo(88.0f);
    CHECK(message.isActive());
    CHECK(decree.isActive());
    advanceTo(91.0f);
    CHECK_FALSE(message.isActive());
    CHECK(decree.isActive());
    advanceTo(96.0f);
    CHECK_FALSE(decree.isActive());
    CHECK(reply.isActive());
    CHECK(assistant.isActive());
    CHECK_FALSE(angel.isActive());
    advanceTo(98.0f);
    CHECK_FALSE(reply.isActive());
    CHECK_FALSE(assistant.isActive());
    REQUIRE(angel.isActive());
    const auto launch = angel.getTransform().position;
    advanceTo(106.0f);
    CHECK(std::abs(glm::dot(closed, doors.getTransform().rotation)) < 0.97f);
    const std::array departing{child(gate, "Duty clerk 1"), child(gate, "Duty clerk 2"), child(gate, "Duty clerk 3"),
                               child(gate, "Duty clerk 4"), child(gate, "Duty clerk 5")};
    std::array<float, 5> lastDepth{};
    for (std::size_t i = 0; i < departing.size(); ++i)
        lastDepth[i] = departing[i].getTransform().position.z;
    for (int step = 1; step <= 22; ++step)
    {
        advanceTo(106.0f + 0.1f * step);
        for (std::size_t i = 0; i < departing.size(); ++i)
        {
            CAPTURE(step, i);
            const auto position = departing[i].getTransform().position;
            CHECK(position.z <= lastDepth[i] + 0.001f);
            if (position.z < -9.4f && position.z > -12.6f)
            {
                CHECK(std::abs(position.x) < 1.5f);
                CHECK(position.y > 0.7f);
                CHECK(position.y < 5.0f);
            }
            lastDepth[i] = position.z;
        }
    }
    for (const auto depth : lastDepth)
        CHECK(depth < -12.6f);
    CHECK(angel.getTransform().position.z > doors.getTransform().position.z);
    advanceTo(115.0f);
    CHECK_FALSE(message.isActive());
    CHECK(department.isActive());
    CHECK(machine.isActive());
    CHECK(ball.isActive());
    CHECK(angel.isActive());
    CHECK(glm::distance(angel.getTransform().position, launch) > 0.1f);
    advanceTo(116.0f);
    CHECK(scripts.takeSceneRequest().filename() == "Severn.rmscene");
}

TEST_CASE("The Severn opens on the river and the angel flies towards the cathedral", "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Severn.rmscene", registry, scene));
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::ScriptWorld scripts(scene, registry, project, rm::ScriptServices{.audio = &audio, .allowSceneRequests = true});
    const auto angel = findRoot(scene, "The night shift");
    scripts.update(0.0f);
    const auto bank = findRoot(scene, "Severn at dusk");
    REQUIRE(child(findRoot(scene, "Pedestrians"), "River footpaths").isActive());
    scripts.update(4.0f);
    CHECK(angel.isActive());
    REQUIRE(child(bank, "Some time later in").isActive());
    REQUIRE(child(bank, "Worcester...").isActive());
    const glm::vec3 tower{0.0f, 63.0f, 0.0f};
    auto previous = angel.getTransform().position;
    for (int step = 1; step <= 18; ++step)
    {
        scripts.update(0.25f);
        REQUIRE(angel.isActive());
        const auto current = angel.getTransform().position;
        CHECK(current.z < previous.z);
        CHECK(glm::distance(current, tower) < glm::distance(previous, tower));
        previous = current;
    }
    scripts.update(1.5f);
    CHECK(scripts.takeSceneRequest().filename() == "Foregate.rmscene");
}

TEST_CASE("Foregate lights the credits, rolls the taxi wheels and animates the walkers", "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Foregate.rmscene", registry, scene));
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::ScriptWorld scripts(scene, registry, project, rm::ScriptServices{.audio = &audio, .allowSceneRequests = true});
    const auto angel = findRoot(scene, "The night shift");
    scripts.update(0.0f);
    const auto station = findRoot(scene, "Foregate Street");
    const auto studio = child(station, "A TNRF Studio Game");
    const auto street = child(findRoot(scene, "Pedestrians"), "Street footpaths");
    CHECK_FALSE(studio.isActive());
    CHECK(station.isActive());
    CHECK_FALSE(child(station, "Starring").isActive());
    CHECK_FALSE(findRoot(scene, "The pearly gates").isValid());
    rm::RenderSettings settings;
    scripts.applyPresentation(settings);
    CHECK(settings.lensDefocus == 1.0f);
    scripts.update(1.75f);
    CHECK(studio.isActive());
    CHECK(child(station, "Game").isActive());
    CHECK_FALSE(child(station, "Starring").isActive());
    scripts.update(3.0f);
    CHECK_FALSE(studio.isActive());
    CHECK(child(station, "Starring").isActive());
    CHECK(child(station, "Starring 8").isActive());
    scripts.update(4.25f);
    scripts.applyPresentation(settings);
    CHECK(settings.lensDefocus == 0.0f);
    CHECK_FALSE(child(station, "Starring").isActive());
    REQUIRE(street.isActive());

    // Check rolling distance and direction, including mirrored wheels. A quaternion alone can change sign.
    const auto car = child(findRoot(scene, "Foregate Street"), "Taxi");
    for (const char* name : {"taxiFL", "taxiFR", "taxiRL", "taxiRR"})
    {
        CAPTURE(name);
        const auto wheel = child(car, name);
        const auto start = wheel.getTransform().rotation;
        const float z = car.getTransform().position.z;
        scripts.update(0.05f);
        const float advance = car.getTransform().position.z - z;
        REQUIRE(advance > 0.0f);
        const auto turn = wheel.getTransform().rotation * glm::inverse(start);
        const auto tread = turn * glm::vec3{0.0f, 1.0f, 0.0f};
        CHECK(std::atan2(tread.z, tread.y) * wheel.getTransform().scale.y == Catch::Approx(advance).margin(0.001));
    }

    const auto walkers = street.children();
    REQUIRE_FALSE(walkers.empty());
    const auto& walker = walkers.front();
    REQUIRE(walker.hasComponent<rm::MeshRendererComponent>());
    const auto mesh = walker.getComponent<rm::MeshRendererComponent>().mesh;
    const auto position = walker.getTransform().position;
    scripts.update(0.1f);
    CHECK(glm::distance(position, walker.getTransform().position) > 0.01f);
    CHECK(walker.getComponent<rm::MeshRendererComponent>().mesh != mesh);
    // The courier must drop below the bridge before crossing its front edge at z = 5.905 m.
    scripts.update(4.0f);
    bool belowBridge = false;
    for (int frame = 0; frame < 60; ++frame)
    {
        scripts.update(1.0f / 30.0f);
        REQUIRE(angel.isActive());
        const auto point = angel.getTransform().position;
        if (point.z < 6.42f)
        {
            REQUIRE(point.y < 4.30f);
            belowBridge = true;
        }
    }
    REQUIRE(belowBridge);
    scripts.update(12.0f);
    CHECK(scripts.takeSceneRequest().filename() == "KingCharlesHouse.rmscene");
}

TEST_CASE("John Gregory Court has no pedestrians and the courier reaches the window", "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/JohnGregoryCourt.rmscene", registry, scene));
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::ScriptWorld scripts(scene, registry, project, rm::ScriptServices{.audio = &audio, .allowSceneRequests = true});
    const auto angel = findRoot(scene, "The night shift");
    scripts.update(0.0f);
    CHECK_FALSE(findRoot(scene, "Pedestrians").isValid());
    scripts.update(18.0f);
    REQUIRE(angel.isActive());
    CHECK(angel.getTransform().position.x == Catch::Approx(106.0f).margin(0.4f));
    scripts.update(3.0f);
    CHECK_FALSE(angel.isActive());
    rm::InputState input;
    input.beginFrame();
    input.setKey(rm::Key::Enter, true);
    scripts.update(0.05f, &input);
    CHECK(scripts.destination() == 0);
    CHECK(scripts.takeSceneRequest().filename() == "Flat.rmscene");
}

TEST_CASE("The Worcester camera travels from the courtyard into the furnished room without a cut", "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/JohnGregoryCourt.rmscene", registry, scene));
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::ScriptWorld scripts(scene, registry, project, rm::ScriptServices{.audio = &audio});
    const auto camera = findRoot(scene, "The last bus");
    const auto locations = findRoot(scene, "Location");
    REQUIRE(camera.isValid());
    REQUIRE(locations.isValid());
    const auto children = locations.children();
    const auto court = std::ranges::find_if(children, [](const auto& node) { return node.name() == "John Gregory Court"; });
    const auto room = std::ranges::find_if(children, [](const auto& node) { return node.name() == "Third floor"; });
    REQUIRE(court != children.end());
    REQUIRE(room != children.end());

    scripts.update(0.0f);
    auto previous = camera.getTransform();
    bool crossedPane = false;
    for (int frame = 1; frame <= 24 * 30; ++frame)
    {
        CAPTURE(frame);
        scripts.update(1.0f / 30.0f);
        REQUIRE(locations.isActive());
        REQUIRE(room->isActive());
        if (frame < 22 * 30)
        {
            REQUIRE(court->isActive());
        }
        // The old window wipe concealed a teleport between two disconnected sets.
        const auto current = camera.getTransform();
        REQUIRE(glm::distance(previous.position, current.position) < 0.30f);
        REQUIRE(std::abs(glm::dot(previous.rotation, current.rotation)) > 0.9998f);
        // Street glazing at z = -0.118 m. Keep the lens inside the lower light, clear of the
        // centre mullion, transom and the two curtain stacks through the full depth of the reveal.
        if (frame > 20 * 30 && current.position.z < 0.04f && current.position.z > -0.52f)
        {
            CHECK(current.position.x > 105.85f);
            CHECK(current.position.x < 106.47f);
            CHECK(current.position.y > 9.38f);
            CHECK(current.position.y < 10.71f);
            REQUIRE(court->isActive());
        }
        if (previous.position.z >= -0.118f && current.position.z < -0.118f)
        {
            CHECK_FALSE(crossedPane);
            crossedPane = true;
        }
        previous = current;
    }
    CHECK(crossedPane);
    CHECK(previous.position.z < 0.0f);
    CHECK(previous.position.y > 9.0f);
}

TEST_CASE("The flat only submits the street when a window can be in view", "[tnrf][scripting][renderer]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Flat.rmscene", registry, scene));
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    rm::ScriptWorld scripts(scene, registry, project, {.audio = &audio});
    const auto court = findRoot(scene, "John Gregory Court");
    const auto street = child(court, "Street through the windows");
    const auto road = child(street, "Sherriff Street");
    const auto glass = child(court, "Atelier court7 Clear Study windows");
    const auto rain = findRoot(scene, "Rain curtain");
    REQUIRE(rain.isValid());
    CHECK_FALSE(child(court, "Adjoining flats (exterior shot only)").isActiveInHierarchy());
    rm::InputState input;
    for (int i = 0; i < 130; ++i)
    {
        input.beginFrame();
        scripts.update(0.05f, &input);
    }
    REQUIRE(scripts.wantsRelativeMouse());
    const auto turn = [&](float degrees)
    {
        input.beginFrame();
        input.addMouseDelta({degrees / 0.129f, 0.0f});
        scripts.update(0.016f, &input);
    };
    // Seated at the monitor, turn right to the window and then left to the door.
    turn(90.0f);
    CHECK(road.isActiveInHierarchy());
    CHECK(rain.isActive());
    turn(-180.0f);
    CHECK_FALSE(road.isActiveInHierarchy());
    CHECK_FALSE(rain.isActive());
    CHECK(glass.isActiveInHierarchy());
    turn(180.0f);
    CHECK(road.isActiveInHierarchy());
    CHECK(rain.isActive());
}

TEST_CASE("TNRF books play through Worcester into the flat without advancing old saves", "[tnrf][scripting][save]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    rm::test::TemporaryDirectory saves;
    rm::test::LogCapture log;
    const auto file = saves.path() / "slot2.sav";
    const auto read = [&]()
    {
        std::ifstream stream(file);
        std::string data;
        stream >> data;
        return data;
    };
    rm::Scene scene;
    REQUIRE(rm::loadScene(project / "Scenes/Title.rmscene", registry, scene));
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    const auto loadScripts = [&](int arrival)
    {
        rm::ScriptServices services{.audio = &audio, .allowSceneRequests = true, .arrival = arrival,
                                    .saveDirectory = saves.path()};
        return std::make_unique<rm::ScriptWorld>(scene, registry, project, services);
    };
    auto scripts = loadScripts(0);
    const auto active = [&](const char* name)
    {
        const auto root = findRoot(scene, name);
        return root.isValid() && root.isActive();
    };
    rm::InputState input;
    const auto play = [&](const char* sequence)
    {
        // Frame counts at 20 Hz. E confirms, X selects erase, B cancels and a dash releases all controls.
        std::istringstream steps(sequence);
        int count = 0;
        std::string key;
        while (steps >> count >> key)
        {
            for (int i = 0; i < count; ++i)
            {
                input.beginFrame();
                input.setKey(rm::Key::Enter, key.find('E') != std::string::npos);
                input.setKey(rm::Key::Down, key.find('X') != std::string::npos);
                input.setKey(rm::Key::Backspace, key.find('B') != std::string::npos);
                input.setKey(rm::Key::Tab, key.find('T') != std::string::npos);
                input.setKey(rm::Key::E, key.find('P') != std::string::npos);
                input.setKey(rm::Key::Right, key.find('R') != std::string::npos);
                input.setKey(rm::Key::W, key.find('W') != std::string::npos);
                const bool shortcut = key == "address" || key == "start" || key == "reload" || key == "system" ||
                                      key == "updates" || key == "lock" || key == "save" || key == "blank" ||
                                      key == "undo" || key == "revert" || key == "manager" || key == "overview" ||
                                      key == "folder" || key == "cut" || key == "paste" || key == "power";
                input.setKey(rm::Key::LeftCtrl, shortcut);
                input.setKey(rm::Key::N, key == "blank" || key == "folder");
                input.setKey(rm::Key::LeftShift, key == "folder" || key == "power" || key == "switcher");
                input.setKey(rm::Key::X, key == "cut");
                input.setKey(rm::Key::V, key == "paste");
                input.setKey(rm::Key::Delete, key == "delete");
                input.setKey(rm::Key::Z, key == "undo");
                input.setKey(rm::Key::O, key == "revert");
                input.setKey(rm::Key::T, key == "manager");
                input.setKey(rm::Key::Q, key == "overview");
                input.setKey(rm::Key::R, key == "reload");
                input.setKey(rm::Key::Space, key == "start");
                input.setKey(rm::Key::L, key == "address" || key == "lock");
                input.setKey(rm::Key::C, key == "c");
                input.setKey(rm::Key::H, key == "h");
                input.setKey(rm::Key::I, key == "i" || key == "system");
                input.setKey(rm::Key::U, key == "updates");
                input.setKey(rm::Key::P, key == "p" || key == "power");
                input.setKey(rm::Key::S, key == "stand" || key == "save");
                input.setKey(rm::Key::M, key == "coffee");
                input.setKey(rm::Key::Home, key == "home" || key == "switcher");
                input.setKey(rm::Key::Left, key == "left");
                if (key == "doorway")
                {
                    input.addMouseDelta({-94.0f / 0.129f, 0.0f});
                }
                if (key == "kitchen")
                {
                    input.addMouseDelta({-90.0f / 0.129f, 0.0f});
                }
                // From the chair, look down at the corner of the tower beneath the desk and back.
                if (key == "button" || key == "return")
                {
                    const float sign = key == "button" ? 1.0f : -1.0f;
                    input.addMouseDelta({sign * 59.59f / 0.129f, sign * 25.71f / 0.129f});
                }
                if (key == "drawer" || key == "bed")
                {
                    const bool drawer = key == "drawer";
                    input.addMouseDelta({(drawer ? 26.0f : 150.0f) / 0.129f, (drawer ? 17.0f : -17.0f) / 0.129f});
                }
                input.setGamepadConnected(true);
                input.setGamepadButton(rm::GamepadButton::North, key == "phone");
                input.setGamepadButton(rm::GamepadButton::East, key == "close");
                input.setGamepadButton(rm::GamepadButton::South, key == "use");
                const auto next = scripts->takeSceneRequest();
                if (!next.empty())
                {
                    static constexpr std::array destinations{
                        "Title.rmscene", "Heaven.rmscene", "Severn.rmscene", "Foregate.rmscene",
                        "KingCharlesHouse.rmscene", "Blackpole.rmscene", "DiglisBasin.rmscene",
                        "JohnGregoryCourt.rmscene", "Flat.rmscene"};
                    REQUIRE(std::ranges::find(destinations, next.filename().string()) != destinations.end());
                    const int arrival = scripts->destination();
                    scripts.reset();
                    REQUIRE(rm::loadScene(next, registry, scene));
                    scripts = loadScripts(arrival);
                    scripts->update(0.0f);
                }
                else
                {
                    scripts->update(0.05f, &input);
                }
            }
        }
        CAPTURE(sequence);
        for (const auto& entry : log.messages)
        {
            if (entry.level >= rm::LogLevel::Error)
            {
                FAIL(entry.text);
            }
        }
    };
    const auto canvasClear = [&]()
    {
        const auto canvas = findRoot(scene, "Chapter canvas");
        REQUIRE(canvas.isValid());
        return std::ranges::none_of(canvas.children(), [](const auto& layer) { return layer.isActive(); });
    };
    const auto visible = [&](const char* phrase)
    {
        CHECK(canvasClear());
        return scripts->screens().focusedMarkup().find(phrase) != std::string_view::npos;
    };
    SECTION("An empty book plays the full film and remains available for replay")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 -");
        REQUIRE(active("Chamber of Memories"));
        REQUIRE(read() == "TNRF1/332/0/37214");
        play("65 -");
        REQUIRE(active("The last bus"));
        REQUIRE(active("Einstein quotation"));
        play("480 -");
        REQUIRE(active("The pearly gates"));
        REQUIRE_FALSE(active("Severn at dusk"));
        play("1920 -");
        REQUIRE(active("Severn at dusk"));
        REQUIRE_FALSE(active("Foregate Street"));
        REQUIRE_FALSE(active("Location"));
        play("340 -");
        REQUIRE_FALSE(active("Severn at dusk"));
        REQUIRE(active("Foregate Street"));
        REQUIRE_FALSE(active("Location"));
        play("400 -");
        REQUIRE_FALSE(active("Foregate Street"));
        REQUIRE(active("Location"));
        play("1140 -");
        REQUIRE(active("The last bus"));
        play("24 -");
        REQUIRE(active("The Draw"));
        play("12 -");
        CHECK(active("Marcel"));
        CHECK(active("Chapter 1"));
        CHECK(active("The Draw letters"));
        CHECK(canvasClear());
        play("18 -");
        const auto camera = findRoot(scene, "The Draw");
        const auto portrait = camera.getTransform();
        const auto letters = findRoot(scene, "The Draw letters").getTransform();
        const auto centre = portrait.position + portrait.rotation * glm::vec3(0.0f, 0.0f, -0.28f);
        CHECK(glm::distance(letters.position, centre) < 0.0001f);
        play("112 -");
        REQUIRE(scripts->wantsRelativeMouse());
        CHECK_FALSE(active("Chapter 1"));
        CHECK_FALSE(active("The Draw letters"));
        CHECK(canvasClear());
        const auto chair = findRoot(scene, "Seat");
        const auto coffee = findRoot(scene, "Coffee");
        REQUIRE(chair.isValid());
        REQUIRE(coffee.isValid());
        const auto seated = camera.getTransform().position;
        const auto parked = chair.getTransform().position;
        const auto resting = coffee.getTransform().position;
        CHECK(seated.x == Catch::Approx(106.51f));
        CHECK(seated.y == Catch::Approx(10.355f));
        CHECK(seated.z == Catch::Approx(-1.52f));
        const auto grip = child(coffee, "Handle grip");
        const auto surface = child(coffee, "Coffee surface");
        const auto fingers = child(child(findRoot(scene, "Marcel"), "Keyboard hand"), "Typing fingers");
        REQUIRE(grip.isValid());
        REQUIRE(surface.isValid());
        REQUIRE(fingers.isValid());
        CHECK_FALSE(grip.isActive());
        CHECK(fingers.isActive());
        play("1 coffee 22 -");
        CHECK(coffee.getTransform().position.y > resting.y + 0.20f);
        CHECK(grip.isActive());
        CHECK_FALSE(fingers.isActive());
        const glm::vec3 up(0.0f, 1.0f, 0.0f);
        const auto tilt = coffee.getTransform().rotation;
        CHECK(glm::distance(tilt * up, up) > 0.1f);
        CHECK(glm::distance(tilt * surface.getTransform().rotation * up, up) < 0.001f);
        play("30 -");
        CHECK_FALSE(grip.isActive());
        CHECK(fingers.isActive());
        CHECK(glm::distance(resting, coffee.getTransform().position) < 0.001f);
        CHECK(glm::distance(seated, camera.getTransform().position) < 0.001f);
        play("1 T 12 -");
        REQUIRE_FALSE(scripts->wantsRelativeMouse());
        CHECK(visible("Taco Bell Advisory Group"));
        const auto phone = findRoot(scene, "Phone");
        REQUIRE(phone.isValid());
        CHECK(glm::distance(phone.getTransform().position, seated) < 0.2f);
        CHECK(child(phone, "Handset grip").isActive());
        play("1 home 2 -");
        CHECK(visible("Calculator"));
        CHECK(visible("id=\"card\""));
        play("6 -");
        CHECK_FALSE(visible("id=\"card\""));
        play("1 E 2 -");
        CHECK(visible("id=\"launcher\""));
        play("6 -");
        CHECK_FALSE(visible("id=\"launcher\""));
        CHECK(visible("Messages"));
        play("1 E 2 -");
        play("1 R 2 -");
        CHECK(visible("Palmer Poo TV"));
        // The courier's flash tripped the PC. Its tower lights are dark and the monitor sleeps.
        const auto equipment = child(findRoot(scene, "Third floor"), "Study equipment");
        const auto towerDark = child(equipment, "Tower lights off");
        const auto standby = child(equipment, "Monitor standby LED");
        REQUIRE(towerDark.isValid());
        REQUIRE(standby.isValid());
        CHECK(towerDark.isActive());
        CHECK(standby.isActive());
        play("1 R 2 - 1 E 3 - 1 T 3 - 1 P 24 -");
        CHECK_FALSE(child(phone, "Handset grip").isActive());
        CHECK(visible("luSignal \""));
        CHECK_FALSE(visible("Postbox"));
        play("1 B 8 - 1 button 1 P 1 return 1 -");
        CHECK_FALSE(towerDark.isActive());
        CHECK(standby.isActive());
        play("40 -");
        CHECK_FALSE(standby.isActive());
        play("1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 -");
        CHECK(visible("Postbox"));
        CHECK_FALSE(visible("id=\"win4\""));
        CHECK(visible("data-action=\"task1\""));
        CHECK(visible("data-action=\"task6\""));
        CHECK_FALSE(visible("data-action=\"task2\""));
        CHECK(visible("desk-bin.png"));
        CHECK_FALSE(visible("final_v3.zip"));
        // Wrap to Files, set the second picture, then open the project.
        play("1 left 1 - 1 E 6 - 1 X 2 - 1 E 2 -");
        CHECK(visible("After Hours.png"));
        CHECK(visible("class=\"background\" src=\"art/sky.png\""));
        CHECK(visible("Current wallpaper"));
        play("1 R 2 - 1 E 3 -");
        CHECK(visible("Highcastle.rmproject"));
        CHECK(visible("id=\"win6\""));
        play("1 start 1 - 1 R 1 - 1 R 1 - 1 R 1 -");
        // Launch Browser from Start, cycle sites and minimise. Restore
        // the same tab, then return to the story without closing Studio.
        play("1 R 1 - 1 R 1 - 1 E 6 - 1 R 2 -");
        CHECK(visible("Riverside landing"));
        CHECK(visible("id=\"win2\""));
        CHECK(visible("id=\"win4\""));
        play("1 B 5 -");
        CHECK_FALSE(visible("id=\"win2\""));
        play("1 E 5 -");
        CHECK(visible("Riverside landing"));
        play("1 B 5 - 1 left 1 - 1 left 1 - 1 E 2 -");
        CHECK(visible("Your wish is ready"));
        play("1 E 4 -");
        CHECK(visible("Delivery confirmed"));
        play("1 B 2 - 1 B 16 - 1 T 12 - 1 E 4 - 1 B 4 -");
        CHECK(canvasClear());
        REQUIRE(scripts->wantsRelativeMouse());
        CHECK(glm::distance(seated, camera.getTransform().position) < 0.001f);
        play("1 stand 27 -");
        CHECK_FALSE(active("Marcel"));
        CHECK(camera.getTransform().position.y > seated.y + 0.38f);
        CHECK(chair.getTransform().position.x < parked.x - 0.08f);
        play("1 use 27 -");
        CHECK(active("Marcel"));
        CHECK(glm::distance(parked, chair.getTransform().position) < 0.001f);
        CHECK(glm::distance(seated, camera.getTransform().position) < 0.001f);
        play("1 stand 27 -");
        const auto drawer = findRoot(scene, "Open drawer");
        REQUIRE(drawer.isValid());
        const auto closed = drawer.getTransform().position;
        play("1 drawer 1 P 10 -");
        CHECK(drawer.getTransform().position.x == Catch::Approx(closed.x + 0.27f));
        play("1 P 10 -");
        CHECK(glm::distance(closed, drawer.getTransform().position) < 0.001f);
        // Walking into the recess stops at the foot of the bed.
        play("1 bed 30 W");
        const auto position = camera.getTransform().position;
        CHECK(position.z > -3.08f);
        CHECK(position.z <= -2.98f);
        play("22 B 18 -");
        REQUIRE(active("Start seal"));
        REQUIRE_FALSE(active("Studio ident"));
        REQUIRE_FALSE(active("Chamber of Memories"));
        CHECK(read() == "TNRF1/332/0/37214");

        // Reopen the same book and skip only its page flight.
        play("1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 -");
        REQUIRE(active("The last bus"));
        play("1 E 18 -");
        REQUIRE(active("The Draw"));
        play("1 E 2 - 1 phone 8 - 24 close 2 -");
        REQUIRE(active("The Draw"));
        // Walk through the bedroom doorway, past the dining table and into the hall.
        play("1 stand 27 - 1 doorway 28 W 1 kitchen 42 W");
        const auto hall = findRoot(scene, "The Draw").getTransform().position;
        CHECK(hall.x > 108.2f);
        CHECK(hall.z < -6.5f);
        CHECK(canvasClear());
        play("1 use 20 -");
        REQUIRE(active("Start seal"));
        CHECK(read() == "TNRF1/332/0/37214");
    }
    SECTION("Worcester Wire opens the late edition on the PC and the pocket edition on the phone")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 2 - 1 E 8 - 1 E 4 -");
        REQUIRE(visible("Mystery glow over the Severn"));
        CHECK(visible("Latest news"));
        CHECK(visible("wire-specials.jpg"));
        CHECK(visible("weDesk"));
        play("1 address 1 - 1 c 1 - 1 h 1 - 1 i 1 - 1 p 1 - 1 E 3 -");
        REQUIRE(visible("gander.local/find/chip"));
        CHECK(visible("go:mealdealers/2"));
        // Receive a reply on Home. Its banner timeout must never dismiss the next browser page.
        play("1 B 8 - 1 B 17 - 1 T 12 - 1 E 2 - 1 home 29 -");
        REQUIRE(visible("class=\"notification\""));
        play("1 W 2 - 1 E 10 - 1 E 10 -");
        REQUIRE(visible("Mystery glow over the Severn"));
        CHECK(visible("Latest headlines"));
        CHECK(visible("phoneToolbar"));
        CHECK_FALSE(visible("weDesk"));
    }
    SECTION("Rightmoan keeps the property search and illustrated listings on the second tab")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 2 - 1 E 8 - 1 R 3 -");
        REQUIRE(visible("rightmoan.local"));
        CHECK(visible("rm-local.jpg"));
        CHECK(visible("go:rightmoan/rent"));
        CHECK(visible("go:rightmoan/buy"));
        CHECK(visible("Cottage with parking"));
        CHECK(visible("go:rightmoan/parents"));
        CHECK(read() == "TNRF1/332/0/37214");
    }
    SECTION("Crumbs Club awards one bonus stamp for a successful timed lift")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 2 - 1 E 8 - 1 X 2 - 1 X 2 - 1 X 2 - 1 E 8 -");
        REQUIRE(visible("crumbs.local"));
        REQUIRE(visible("cc-club.jpg"));
        play("1 X 2 - 1 X 2 - 1 X 2 - 1 E 8 -");
        REQUIRE(visible("The Dunk Test."));
        play("1 E 39 - 1 E 3 -");
        REQUIRE(visible("Perfect dunk!"));
        CHECK(visible("My stamp card   1/10"));
        play("1 E 39 - 1 E 3 -");
        CHECK(visible("Keith refuses to pay out twice."));
        CHECK(visible("My stamp card   1/10"));
    }
    SECTION("Y opens the public CyberBus timeline on both devices without posting controls")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 2 - 1 E 8 - 1 X 2 - 1 X 2 - 1 X 2 - 1 X 2 - 1 E 8 -");
        REQUIRE(visible("chatter.local"));
        CHECK(visible("CyberBus just completed"));
        CHECK(visible("Readers added context"));
        CHECK(visible("y-news.jpg"));
        CHECK(visible("yxRail"));
        CHECK_FALSE(visible("go:chatter/compose"));
        play("1 B 8 - 1 B 17 - 1 T 12 - 1 home 10 - 1 W 2 - 1 E 10 -");
        play("1 X 2 - 1 X 2 - 1 X 2 - 1 X 2 - 1 E 8 -");
        REQUIRE(visible("CyberBus just completed"));
        CHECK(visible("Egon Musk"));
        CHECK(visible("yxBar"));
        CHECK_FALSE(visible("yxRail"));
        CHECK_FALSE(visible("go:chatter/compose"));
    }
    SECTION("Luma routes window actions to the right app and keeps Gander on its own tab")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 5 -");
        REQUIRE(visible("Luma"));
        CHECK(visible("Search apps and files"));
        CHECK(visible("fix later.txt"));
        play("1 R 1 - 1 E 8 - 1 R 2 -");
        REQUIRE(visible("rightmoan.local"));
        CHECK(visible("class=\"gtabs\" data-action=\"drag2\""));
        CHECK_FALSE(visible("gkeys"));
        play("1 B 8 - 1 start 2 - 1 R 1 - 1 E 8 -");
        CHECK(visible("7:web:like_1"));
        CHECK_FALSE(visible("gtabs"));
        play("1 start 1 - 1 R 1 - 1 E 8 -");
        CHECK(visible("8:web:go:sloptube/bridge"));
        CHECK(visible("sleepScroll7"));
        CHECK_FALSE(visible("gtabs"));
        play("1 B 8 - 1 left 1 - 1 left 1 - 1 E 8 -");
        CHECK(visible("rightmoan.local"));
        CHECK(visible("7:web:like_1"));
    }
    SECTION("The pinned Loot Client signs in and opens the Rejects Rising homepage")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 left 1 - 1 E 70 -");
        REQUIRE(visible("lrLoginArt"));
        play("1 E 20 - 1 E 20 - 1 E 185 -");
        REQUIRE(visible("lrLHero"));
        play("1 E 120 -");
        REQUIRE(visible("season-rising.png"));
        CHECK(visible("12:feature:0"));
        CHECK(visible("12:tab:collection"));
        CHECK(visible("12:play"));
    }
    SECTION("Explorer and Notepad share folders, edits and recycled documents")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 left 1 - 1 E 14 -");
        REQUIRE(visible("After Hours.png"));
        CHECK(visible("Pictures - File Explorer"));
        CHECK(visible("menu:files"));
        CHECK(visible("drive:type"));
        play("1 folder 1 - 1 h 1 - 1 i 1 - 1 E 1 - 1 E 3 -");
        CHECK(visible("This folder is empty."));
        play("1 blank 1 - 1 c 1 - 1 E 14 - 1 h 1 - 1 i 1 - 1 E 1 - 1 p 1 - 1 save 2 -");
        CHECK(visible("c.txt  -  Notepad"));
        CHECK(visible("menu:edit"));
        CHECK(visible("hi\np<span"));
        play("1 revert 3 - 1 cut 1 - 1 R 1 - 1 paste 2 -");
        CHECK(visible("c.txt"));
        play("1 delete 2 -");
        CHECK_FALSE(visible("drive:pick202"));
        play("1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 -");
        REQUIRE(visible("drive:pick202"));
        play("1 E 2 -");
        CHECK_FALSE(visible("drive:pick202"));
        play("1 left 1 - 1 left 1 - 1 left 1 - 1 left 1 -");
        CHECK(visible("drive:pick202"));
    }
    SECTION("Lock preserves the editor but restarting Luma clears the running apps")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        // The monitor stays asleep until the graphics card sends a picture, then names its input.
        play("1 button 1 P 1 return 1 P 20 -");
        CHECK(visible("luBlank \""));
        CHECK(visible("luSignal hidden"));
        play("26 -");
        CHECK(visible("luBios"));
        CHECK(visible("luUefi hidden"));
        CHECK_FALSE(visible("luInput hidden"));
        play("22 -");
        CHECK(visible("luBios"));
        CHECK_FALSE(visible("luUefi hidden"));
        play("38 -");
        CHECK(visible("luBlank lit"));
        CHECK(visible("luInput hidden"));
        play("30 -");
        CHECK(visible("luBrand"));
        CHECK(visible("luSpinner hidden"));
        play("45 -");
        CHECK(visible("luSpinner"));
        CHECK_FALSE(visible("luSpinner hidden"));
        play("60 -");
        CHECK(visible("luBlank"));
        play("45 -");
        CHECK(visible("Click or swipe up"));
        play("1 E 16 - 1 E 16 -");
        CHECK(visible("Signing in"));
        play("35 -");
        CHECK_FALSE(visible("World.rmscene"));
        CHECK_FALSE(visible("Build tools"));
        play("1 start 2 - 1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 - 1 E 20 -");
        REQUIRE(visible("World.rmscene"));
        CHECK_FALSE(visible("4:build"));
        play("1 system 3 -");
        CHECK(visible("Task Manager"));
        play("1 updates 3 -");
        CHECK(visible("Update and restart"));
        play("1 lock 3 -");
        CHECK(visible("Click or swipe up"));
        play("1 E 16 - 1 E 48 -");
        CHECK(visible("World.rmscene"));
        play("1 save 2 -");
        CHECK(visible("Saved Highcastle.rmproject"));
        play("1 E 4 - 1 W 3 -");
        CHECK(visible("rmHero"));
        CHECK(visible("Playtest"));
        play("1 E 3 -");
        CHECK_FALSE(visible("rmHero"));
        CHECK(visible("Load example"));
        play("1 blank 1 - 1 save 1 - 1 undo 1 -");
        CHECK(visible("World.rmscene  *"));
        play("1 revert 1 - 1 manager 12 -");
        REQUIRE(visible("tm:pick4"));
        CHECK_FALSE(visible("Local account"));
        CHECK(visible("tm:graph"));
        CHECK(visible("End task"));
        play("1 T 3 -");
        CHECK(visible("tmChart"));
        play("1 T 1 - 1 delete 3 -");
        CHECK_FALSE(visible("World.rmscene"));
        CHECK(visible("tm:pick9"));
        // Save one character in Pictures, then leave another in the open draft.
        play("1 home 1 - 1 left 1 - 1 E 14 - 1 blank 1 - 1 c 1 - 1 E 13 - 1 h 1 - 1 save 1 - 1 i 1 -");
        REQUIRE(visible("hi<span class=\"npCaret\""));
        play("1 power 2 - 1 X 1 - 1 X 1 - 1 E 20 -");
        REQUIRE(visible("luBios"));
        play("1 E 18 - 1 E 16 - 1 E 48 -");
        REQUIRE(visible("desk-bin.png"));
        CHECK_FALSE(visible("tm:pick9"));
        CHECK_FALSE(visible("npCaret"));
        CHECK_FALSE(visible("id=\"win6\""));
        CHECK_FALSE(visible("World.rmscene"));
        play("1 start 2 - 1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 - 1 E 20 - 1 E 4 -");
        CHECK(visible("Pearls   0 / 0"));
        play("1 start 1 - 1 R 1 - 1 R 1 - 1 E 14 -");
        REQUIRE(visible("c.txt"));
        play("1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 E 14 -");
        CHECK(visible("h<span class=\"npCaret\""));
        CHECK_FALSE(visible("hi<span class=\"npCaret\""));
    }
    SECTION("Shutting down darkens the tower before the monitor reports no signal and sleeps")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        const auto equipment = child(findRoot(scene, "Third floor"), "Study equipment");
        const auto towerDark = child(equipment, "Tower lights off");
        const auto standby = child(equipment, "Monitor standby LED");
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 -");
        REQUIRE(visible("taskbar"));
        CHECK_FALSE(towerDark.isActive());
        CHECK_FALSE(standby.isActive());
        play("1 power 2 - 1 X 1 - 1 E 4 -");
        REQUIRE(visible("Shutting down"));
        CHECK_FALSE(towerDark.isActive());
        play("46 -");
        CHECK(towerDark.isActive());
        CHECK(visible("luBlank lit"));
        play("24 -");
        CHECK(visible("luSignal \""));
        CHECK_FALSE(standby.isActive());
        play("80 -");
        CHECK(visible("luBlank \""));
        CHECK(standby.isActive());
        play("1 E 2 -");
        CHECK(visible("luSignal \""));
        CHECK_FALSE(standby.isActive());
        play("80 -");
        CHECK(standby.isActive());
        CHECK(visible("luBlank \""));
        // Clicking cannot start a switched-off PC. The tower button can.
        play("1 E 2 - 1 B 8 - 1 button 1 P 1 return 40 -");
        CHECK_FALSE(towerDark.isActive());
        CHECK_FALSE(standby.isActive());
        play("1 P 20 -");
        CHECK(visible("luBios"));
    }
    SECTION("Opening Start preserves Chip Run's numeric high score through the end of a round")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 5 - 1 R 1 - 1 R 1 - 1 R 1 - 1 R 1 - 1 E 15 -");
        REQUIRE(visible("Catch the chips"));
        CHECK(visible("BEST&#160;&#160;0"));
        play("1 E 250 -");
        CHECK(visible("Play again"));
        CHECK(visible("BEST&#160;&#160;1"));
    }
    SECTION("Luma cold starts, background transfers and repeat visits use the desktop clock")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 1 - 1 E 4 -");
        CHECK(visible("pcSplash"));
        play("12 - 1 E 2 -");
        CHECK_FALSE(visible("pcSplash"));
        REQUIRE(visible("Connecting to wire.local"));
        play("6 -");
        CHECK(visible("gViewport pending2"));
        play("1 R 25 - 1 left 2 -");
        CHECK(visible("Mystery glow over the Severn"));
        CHECK(visible("gViewport pending0"));
        play("1 reload 2 -");
        CHECK(visible("Connecting to wire.local"));
        play("1 B 24 - 1 E 2 -");
        CHECK_FALSE(visible("pcSplash"));
        CHECK(visible("gViewport pending0"));
    }
    SECTION("The phone inbox opens installed apps and the switcher resumes the inbox")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 T 12 - 1 home 10 - 1 R 1 - 1 E 10 -");
        REQUIRE(visible("postBody"));
        CHECK_FALSE(visible("phoneToolbar"));
        play("1 E 10 -");
        REQUIRE(visible("ossloptube"));
        play("1 switcher 3 - 1 R 3 -");
        CHECK(visible("appcard preview"));
        play("1 E 10 -");
        CHECK(visible("postBody"));
        CHECK_FALSE(visible("ossloptube"));
        play("1 lock 5 -");
        REQUIRE(visible("Swipe up to unlock"));
        play("1 E 10 -");
        CHECK(visible("Calculator"));
        CHECK_FALSE(visible("Swipe up to unlock"));
    }
    SECTION("Phone services use their own navigation and retain their place across Home")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 T 12 - 1 home 10 - 1 W 1 - 1 R 1 - 1 R 1 - 1 E 10 -");
        REQUIRE(visible("osmealdealers"));
        CHECK_FALSE(visible("gtabs"));
        play("1 R 2 - 1 home 9 - 1 R 1 - 1 E 9 -");
        CHECK(visible("osparcel"));
        play("1 home 9 - 1 W 1 - 1 E 9 -");
        CHECK(visible("ossloptube"));
        play("1 home 9 - 1 left 1 - 1 E 9 -");
        CHECK(visible("oschatter"));
        play("1 home 9 - 1 X 1 - 1 E 9 -");
        CHECK(visible("osmealdealers"));
        CHECK(visible("Add £2 with DAZ"));
        play("1 B 1 -");
        CHECK(visible("Open near you"));
    }
    SECTION("Mild Panic shares a card across both devices and reopens the selected book")
    {
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        // Home, up to Gander, right to banking. Freeze Marcel's card.
        play("1 T 12 - 1 home 10 - 1 W 2 - 1 R 2 - 1 E 10 -");
        REQUIRE(visible("Freeze card"));
        play("1 E 3 -");
        REQUIRE(visible("Thaw card"));
        CHECK(read() == "TNRF1/332/0/37214");
        CHECK(std::filesystem::file_size(file) > read().size());

        play("1 T 12 - 1 button 1 P 1 return 1 P 20 - 1 E 18 - 1 E 16 - 1 E 48 - 1 start 2 - 1 R 2 - 1 E 8 -");
        REQUIRE(visible("gander.local"));
        play("1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 X 1 - 1 E 2 -");
        REQUIRE(visible("Thaw card"));
        play("1 B 8 - 1 B 17 - 22 B 18 -");
        REQUIRE(active("Start seal"));
        play("1 E 75 - 1 E 28 - 1 E 2 - 1 E 2 - 1 E 18 - 1 E 3 -");
        REQUIRE(active("The Draw"));
        play("1 T 12 - 1 home 10 - 1 W 2 - 1 R 2 - 1 E 10 -");
        CHECK(visible("Thaw card"));
    }
    SECTION("A completed book cannot resume the retired campaign")
    {
        // Restart the title scripts after installing a valid late-game checkpoint.
        const std::string previous = "TNRF1/8/0/17385";
        std::ofstream(file, std::ios::binary) << previous;
        scripts.reset();
        scripts = loadScripts(0);
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 67 -");
        REQUIRE(active("The last bus"));
        play("1 E 18 -");
        REQUIRE(active("The Draw"));
        play("1 E 2 - 22 B 18 -");
        REQUIRE(active("Start seal"));
        CHECK_FALSE(active("Studio ident"));
        CHECK(read() == previous);

        // Cancellation preserves the original bytes. Only a confirmed erase removes the file.
        play("1 E 75 - 1 E 28 -");
        REQUIRE(active("Erase seal"));
        play("1 X 1 - 1 E 15 - 1 B 1 -");
        REQUIRE(read() == previous);
        play("1 X 1 - 1 E 15 - 1 X 1 - 1 E 2 -");
        CHECK_FALSE(std::filesystem::exists(file));
        CHECK_FALSE(active("Erase seal"));
    }
    CHECK_FALSE(std::filesystem::exists(saves.path() / "slot1.sav"));
    CHECK_FALSE(std::filesystem::exists(saves.path() / "slot3.sav"));
}

TEST_CASE("TNRF flies through the window and opens each book in one scene", "[editor][play][tnrf]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    rm::Scene edited;
    REQUIRE(rm::loadScene(project / "Scenes/Title.rmscene", registry, edited));
    const std::string original = rm::serializeScene(edited, registry);
    CHECK(edited.registry().view<rm::UiButtonComponent>().empty());
    CHECK(edited.registry().view<rm::UiImageComponent>().empty());
    CHECK(edited.registry().view<rm::UiTextComponent>().empty());

    rm::test::LogCapture log;
    const rm::ResourceRegistry resources;
    PlayMode play;
    REQUIRE(play.start(edited, registry, rm::ShowcaseScene{}, resources, project, rm::AudioOutput::None));
    auto pointAt = [&play](const char* cameraName, const char* propName, bool down)
    {
        const auto camera = findRoot(play.scene(), cameraName);
        const auto prop = findRoot(play.scene(), propName);
        REQUIRE(camera.isValid());
        REQUIRE(prop.isValid());
        const auto& transform = camera.getTransform();
        const auto direction = glm::inverse(transform.rotation) * (prop.getTransform().position - transform.position);
        const float halfHeight = std::tan(camera.getComponent<rm::CameraComponent>().verticalFov * 0.5f);
        constexpr float aspect = 16.0f / 9.0f;
        return rm::ScriptPointer{{direction.x / (-direction.z * halfHeight * aspect),
                                  direction.y / (-direction.z * halfHeight)}, aspect, down};
    };
    auto clickProp = [&play, &pointAt](const char* camera, const char* prop)
    {
        play.update(0.016f, {}, nullptr, pointAt(camera, prop, false));
        play.update(0.016f, {}, nullptr, pointAt(camera, prop, true));
        play.update(0.016f, {}, nullptr, pointAt(camera, prop, false));
    };

    play.update(2.8f);
    const auto camera = findRoot(play.scene(), "Kingdom camera");
    REQUIRE(camera.isValid());
    CHECK(findRoot(play.scene(), "Studio ident").isActive());
    CHECK_FALSE(findRoot(play.scene(), "Start seal").isActive());
    play.update(4.2f);
    CHECK_FALSE(findRoot(play.scene(), "Studio ident").isActive());
    CHECK(camera.getTransform().position.z == Catch::Approx(72.0f));
    play.update(8.0f);
    CHECK(camera.getTransform().position.z == Catch::Approx(37.0f));
    CHECK(findRoot(play.scene(), "Start seal").isActive());
    clickProp("Kingdom camera", "Start seal");
    play.update(1.8f);
    CHECK_FALSE(findRoot(play.scene(), "Chamber of Memories").isActive());
    CHECK(camera.getTransform().position.z < 37.0f);
    CHECK(camera.getTransform().position.z > 0.0f);
    play.update(0.4f);
    CHECK(findRoot(play.scene(), "Chamber of Memories").isActive());
    CHECK(camera.getTransform().position.z > 0.0f);
    play.update(1.1f);
    CHECK(findRoot(play.scene(), "Castle masonry").isActive());
    play.update(0.4f);
    CHECK(findRoot(play.scene(), "Castle masonry").isActive());
    REQUIRE(findRoot(play.scene(), "Chamber of Memories").isActive());
    CHECK(camera.getTransform().position.z == Catch::Approx(-6.0f));
    CHECK(play.scene().registry().view<rm::UiButtonComponent>().empty());
    CHECK(play.scene().registry().view<rm::UiImageComponent>().empty());

    play.update(0.016f, {}, nullptr, pointAt("Kingdom camera", "Ruby book", false));
    play.update(0.016f, {}, nullptr, pointAt("Kingdom camera", "Ruby book", true));
    play.update(0.016f, {}, nullptr, pointAt("Kingdom camera", "Sapphire book", false));
    play.update(0.5f);
    CHECK(findRoot(play.scene(), "Ruby book").getTransform().position.z < -17.0f);
    for (const auto* book : {"Ruby book", "Emerald book", "Sapphire book"})
    {
        clickProp("Kingdom camera", book);
        play.update(1.2f);
        CHECK(findRoot(play.scene(), book).getTransform().position.z > -15.0f);
        clickProp("Kingdom camera", "Return seal");
        play.update(1.2f);
        CHECK(findRoot(play.scene(), book).getTransform().position.z < -17.0f);
    }
    clickProp("Kingdom camera", "Return seal");
    play.update(1.8f);
    CHECK_FALSE(findRoot(play.scene(), "Chamber of Memories").isActive());
    play.update(1.9f);
    CHECK(camera.getTransform().position.z == Catch::Approx(37.0f));
    CHECK(findRoot(play.scene(), "Start seal").isActive());
    play.stop();
    REQUIRE(play.start(edited, registry, rm::ShowcaseScene{}, resources, project, rm::AudioOutput::None));
    rm::InputState skip;
    skip.setKey(rm::Key::Enter, true);
    play.update(0.016f, {}, &skip);
    CHECK(findRoot(play.scene(), "Start seal").isActive());
    CHECK_FALSE(findRoot(play.scene(), "Chamber of Memories").isActive());
    play.stop();
    CHECK(rm::serializeScene(edited, registry) == original);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Script pointers track the rendered image inside letterbox bars", "[scripting][input]")
{
    rm::RenderSettings settings;
    settings.aspectRatio = 4.0f / 3.0f;
    CHECK_FALSE(rm::scriptPointerAt(settings, 1920, 1080, {0, 540}, false));
    const auto middle = rm::scriptPointerAt(settings, 1920, 1080, {960, 540}, true);
    REQUIRE(middle);
    CHECK(middle->ndc.x == Catch::Approx(0));
    CHECK(middle->ndc.y == Catch::Approx(0));
    CHECK(middle->aspectRatio == Catch::Approx(4.0f / 3.0f));
    CHECK(middle->down);
}

TEST_CASE("A malformed scene requested during Play leaves the current scene running", "[editor][play]")
{
    rm::test::TemporaryDirectory project;
    const auto scripts = project.path() / "Scripts/Lua";
    const auto scenes = project.path() / "Scenes";
    std::filesystem::create_directories(scripts);
    std::filesystem::create_directories(scenes);
    std::ofstream(scenes / "Broken.rmscene") << "{ broken file }";
    std::ofstream(scripts / "Switch.lua") << R"(
return { onStart = function(self)
    assert(rm.scene.requestLoad("Scenes/Broken.rmscene"))
end, onUpdate = function(self, dt)
    self.gameObject:getTransform().position = Vec3(2, 0, 0)
end }
)";
    const auto registry = makeRegistry();
    rm::Scene scene;
    auto actor = scene.createGameObject("Actor");
    actor.addComponent<rm::ScriptComponent>().script = "Scripts/Lua/Switch.lua";
    const rm::ResourceRegistry resources;
    rm::test::LogCapture log;
    PlayMode play;
    REQUIRE(play.start(scene, registry, rm::ShowcaseScene{}, resources, project.path(), rm::AudioOutput::None));
    CHECK_FALSE(play.update(0.1f).has_value());
    CHECK_FALSE(play.update(0.1f).has_value());
    REQUIRE(play.scene().findByGuid(actor.guid()).isValid());
    CHECK(play.scene().findByGuid(actor.guid()).getTransform().position.x == 2.0f);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 1);
}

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

TEST_CASE("Worcester walkers keep clear of one another along all five footpaths", "[tnrf][scripting]")
{
    const auto project = std::filesystem::path(RM_SHOWCASE_PROJECT_DIR).parent_path() / "TNRF";
    const auto registry = makeRegistry();
    const rm::ResourceRegistry resources;
    rm::AudioWorld audio(resources, rm::AudioOutput::None);
    // Keep the actual film camera and taxi running. Both affect the walking routes.
    const auto follow = [&](const char* file, const char* name, int seconds)
    {
        CAPTURE(name);
        rm::Scene scene;
        REQUIRE(rm::loadScene(project / "Scenes" / file, registry, scene));
        rm::ScriptWorld scripts(scene, registry, project, rm::ScriptServices{.audio = &audio});
        const auto people = findRoot(scene, "Pedestrians");
        scripts.update(0.0f);
        const auto group = child(people, name);
        const auto walkers = group.children();
        REQUIRE(walkers.size() > 1);
        for (int tick = 0; tick < seconds * 10; ++tick)
        {
            REQUIRE(group.isActive());
            for (std::size_t i = 0; i < walkers.size(); ++i)
            {
                const auto& a = walkers[i].getTransform().position;
                for (std::size_t j = 0; j < i; ++j)
                {
                    const auto& b = walkers[j].getTransform().position;
                    CAPTURE(tick, i, j);
                    // Widest swept pose radius is 0.615 m. Scales of the largest two walkers are 1.095 and 1.056.
                    REQUIRE(std::hypot(a.x - b.x, a.z - b.z) >= 1.33f);
                }
            }
            scripts.update(0.1f);
        }
    };
    follow("Severn.rmscene", "River footpaths", 10);
    follow("Foregate.rmscene", "Street footpaths", 25);
    follow("KingCharlesHouse.rmscene", "Pub footpaths", 13);
    follow("Blackpole.rmscene", "Market footpaths", 13);
    follow("DiglisBasin.rmscene", "Quay footpaths", 13);
}
