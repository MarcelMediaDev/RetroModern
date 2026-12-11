// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcasePlayTests.cpp
//  Description: Plays the committed Showcase project headless: its scene and scripts load without errors, the
//               teleport buttons work, and collecting the stars runs through the HUD to the finale.
// =====================================================================================================================

#include "Editor/Application/PlayMode.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Input/InputState.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Engine/Serialization/TerrainSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/trigonometric.hpp>

#include <cmath>
#include <filesystem>
#include <string>

namespace
{

rm::GameObject find(rm::Scene& scene, const std::string& name)
{
    for (const auto entity : scene.registry().view<rm::IdComponent, rm::MetadataComponent>())
    {
        const auto& metadata = scene.registry().get<rm::MetadataComponent>(entity);
        if (metadata.name == name)
        {
            return scene.findByGuid(scene.registry().get<rm::IdComponent>(entity).id);
        }
    }
    return {};
}

// The Showcase project, played with no window and no sound.
class Session
{
public:
    Session()
    {
        rm::registerSceneTypes(m_registry);
        const std::filesystem::path project = RM_SHOWCASE_PROJECT_DIR;
        REQUIRE(rm::loadScene(project / "Scenes" / "Main.rmscene", m_registry, m_scene));
        const rm::GameObject terrain = find(m_scene, "Terrain");
        REQUIRE(terrain.isValid());
        auto field = rm::loadTerrain(project / "Assets" / "World" / "Terrain-Showcase.rmterrain");
        REQUIRE(field);
        m_terrains.set(terrain.getComponent<rm::TerrainComponent>().terrain, std::move(*field));
        REQUIRE(m_play.start(m_scene, m_registry, m_showcase, m_resources, project, rm::AudioOutput::None));
    }

    void run(int frames)
    {
        for (int frame = 0; frame < frames; ++frame)
        {
            m_play.update(1.0f / 60.0f);
            m_play.fixedUpdate(1.0f / 60.0f, m_geometry, m_library, m_terrains, m_resources);
        }
    }

    [[nodiscard]] rm::GameObject object(const std::string& name) { return find(m_play.scene(), name); }
    [[nodiscard]] std::string text(const std::string& name)
    {
        return object(name).getComponent<rm::UiTextComponent>().text;
    }
    // Puts the player at the star (or key), so that touching it picks it up.
    void touch(const std::string& name, float feetBelow = 1.2f)
    {
        const rm::GameObject star = object(name);
        REQUIRE(star.isValid());
        const glm::vec3 where = star.getTransform().position;
        object("Player").getTransform().position = where - glm::vec3(0.0f, feetBelow, 0.0f);
        run(20);
    }
    // Stands `distance` metres from the object on the side of the hub, looks at the point `aimAbove` metres above its
    // origin, and presses E once.
    void use(const std::string& name, float aimAbove = 0.0f, float distance = 2.2f)
    {
        const rm::GameObject target = object(name);
        REQUIRE(target.isValid());
        const glm::vec3 at = target.getTransform().position;
        glm::vec3 towardsHub = -glm::vec3(at.x, 0.0f, at.z);
        towardsHub = glm::length(towardsHub) > 0.01f ? glm::normalize(towardsHub) : glm::vec3(0.0f, 0.0f, 1.0f);
        rm::GameObject player = object("Player");
        player.getTransform().position = at + towardsHub * distance + glm::vec3(0.0f, 0.3f, 0.0f);
        run(40); // lands

        const glm::vec3 eye = player.getTransform().position + glm::vec3(0.0f, 1.6f, 0.0f);
        const glm::vec3 direction = glm::normalize(at + glm::vec3(0.0f, aimAbove, 0.0f) - eye);
        const float yaw = std::atan2(-direction.x, -direction.z);
        const float pitch = std::asin(direction.y);
        const auto& state = player.getComponent<rm::PlayerStateComponent>();
        const float degreesPerPixel = player.getComponent<rm::PlayerControllerComponent>().lookSensitivity;
        const float turn = std::remainder(state.yaw - yaw, glm::two_pi<float>());
        rm::PlayerInput input;
        input.look = {glm::degrees(turn) / degreesPerPixel, glm::degrees(state.pitch - pitch) / degreesPerPixel};
        m_play.update(1.0f / 60.0f, input);
        m_play.fixedUpdate(1.0f / 60.0f, m_geometry, m_library, m_terrains, m_resources);
        run(3);

        rm::InputState keys;
        keys.setKey(rm::Key::E, true);
        m_play.update(1.0f / 60.0f, {}, &keys);
        m_play.fixedUpdate(1.0f / 60.0f, m_geometry, m_library, m_terrains, m_resources);
        run(3);
    }

    // How many active objects have this name.
    [[nodiscard]] int countActive(const std::string& name)
    {
        int count = 0;
        rm::Scene& scene = m_play.scene();
        for (const auto entity : scene.registry().view<rm::MetadataComponent>())
        {
            const auto& metadata = scene.registry().get<rm::MetadataComponent>(entity);
            count += (metadata.name == name && metadata.active) ? 1 : 0;
        }
        return count;
    }
    rm::editor::PlayMode& play() { return m_play; }

private:
    rm::ComponentRegistry m_registry;
    rm::Scene m_scene;
    rm::geometry::TerrainLibrary m_terrains;
    rm::geometry::GeometryLibrary m_library;
    rm::GeometrySystem m_geometry;
    rm::ResourceRegistry m_resources;
    rm::ShowcaseScene m_showcase;
    rm::editor::PlayMode m_play;
};

} // namespace

TEST_CASE("The Showcase project starts, runs and its teleport buttons work", "[showcase][play]")
{
    rm::test::LogCapture log;
    Session session;
    session.run(120);
    CHECK(session.text("Stars Text") == "STARS 0/7");
    CHECK(session.object("Player").isValid());

    // The "Go Light" button puts the player at the Light Court's teleport marker.
    const rm::GameObject button = session.object("Go Light");
    REQUIRE(button.isValid());
    session.play().click(button.guid());
    session.run(5);
    const glm::vec3 marker = session.object("Teleport Light").getTransform().position;
    const glm::vec3 player = session.object("Player").getTransform().position;
    CHECK(glm::length(glm::vec2(player.x - marker.x, player.z - marker.z)) < 1.0f);

    // The sounds are not imported in this session (it has no asset database), which is the only thing it warns about.
    for (const rm::test::CapturedMessage& message : log.messages)
    {
        if (message.level >= rm::LogLevel::Warn)
        {
            INFO(message.category << ": " << message.text);
            CHECK(message.text.find("sound is not imported") != std::string::npos);
        }
    }
}

TEST_CASE("Collecting the stars of the Showcase counts them and shows the finale", "[showcase][play]")
{
    rm::test::LogCapture log;
    Session session;
    session.run(30);

    session.touch("Star Shapes");
    CHECK(session.text("Stars Text") == "STARS 1/7");
    session.touch("Star Lua");
    CHECK(session.text("Stars Text") == "STARS 2/7");

    // The Light Court's star appears when all three lamps are on.
    CHECK_FALSE(session.object("Star Light").isActive());
    for (const char* lamp : {"Light Red", "Light Green", "Light Blue"})
    {
        session.object(lamp).setActive(true);
    }
    session.run(5);
    REQUIRE(session.object("Star Light").isActive());
    session.touch("Star Light");
    CHECK(session.text("Stars Text") == "STARS 3/7");

    // The other three are shown by their puzzles; open them here to count them as well.
    CHECK_FALSE(session.object("Star Final").isActive());
    for (const char* name : {"Star Physics", "Star Audio", "Star Visual"})
    {
        session.object(name).setActive(true);
        session.touch(name);
    }
    CHECK(session.text("Stars Text") == "STARS 6/7");
    REQUIRE(session.object("Star Final").isActive());
    CHECK_FALSE(session.object("Victory Panel").isActive());
    session.touch("Star Final");
    CHECK(session.text("Stars Text") == "STARS 7/7");
    CHECK(session.object("Victory Panel").isActive());
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("The Light Court and the Physics Yard puzzles work when used", "[showcase][play]")
{
    rm::test::LogCapture log;
    Session session;
    session.run(30);

    for (const char* colour : {"Red", "Green", "Blue"})
    {
        CHECK_FALSE(session.object(std::string("Light ") + colour).isActive());
        CHECK_FALSE(session.object("Star Light").isActive());
        session.use(std::string("Light ") + colour + " Switch");
        CHECK(session.object(std::string("Light ") + colour).isActive());
    }
    session.run(5);
    CHECK(session.object("Star Light").isActive());

    // The ram slides into the pyramid and the crates that fall make the star appear.
    CHECK_FALSE(session.object("Star Physics").isActive());
    session.use("Ram");
    session.run(420);
    CHECK(session.object("Star Physics").isActive());

    // Using a dispenser makes a copy of its sample.
    CHECK(session.countActive("Ball Template") == 0);
    session.use("Ball Dispenser", 0.65f);
    CHECK(session.countActive("Ball Template") == 1);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("The Audio Garden and the Lua Lab puzzles work when used", "[showcase][play]")
{
    rm::test::LogCapture log;
    Session session;
    session.run(30);

    // The bells: a wrong one starts again, low - high - middle opens the star.
    session.use("Bell High", 0.5f);
    CHECK_FALSE(session.object("Star Audio").isActive());
    for (const char* bell : {"Bell Low", "Bell High"})
    {
        session.use(bell, 0.5f);
        CHECK_FALSE(session.object("Star Audio").isActive());
    }
    session.use("Bell Middle", 0.5f);
    CHECK(session.object("Star Audio").isActive());

    // The door stays locked until the key is taken.
    const float closed = session.object("Hut Door").getTransform().position.y;
    session.use("Hut Door");
    session.run(120);
    CHECK(session.object("Hut Door").getTransform().position.y == closed);
    session.touch("Lab Key", 1.0f);
    CHECK(session.text("Toast") == "YOU FOUND THE KEY!");
    session.use("Hut Door");
    session.run(120);
    CHECK(session.object("Hut Door").getTransform().position.y > closed + 2.5f);

    // The elevator rises when its button is used.
    const float bottom = session.object("Elevator").getTransform().position.y;
    session.use("Elevator Button Down", 0.5f);
    session.run(300);
    CHECK(session.object("Elevator").getTransform().position.y > bottom + 3.0f);
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("The visual scripts of the Visual Lab run", "[showcase][play]")
{
    rm::test::LogCapture log;
    Session session;
    session.run(30);

    // Bobbing moves the gem, Pulse scales the orb, Rainbow changes the lamp's colour.
    const float gem = session.object("Bobbing Gem").getTransform().position.y;
    const float orb = session.object("Pulsing Orb").getTransform().scale.x;
    session.run(40);
    CHECK(session.object("Bobbing Gem").getTransform().position.y != gem);
    CHECK(session.object("Pulsing Orb").getTransform().scale.x != orb);
    const glm::vec3 first = session.object("Rainbow Lamp").getComponent<rm::LightComponent>().color;
    session.run(60);
    CHECK(session.object("Rainbow Lamp").getComponent<rm::LightComponent>().color != first);

    // The pad switches the lamp on while the player stands on it.
    CHECK_FALSE(session.object("Pad Lamp").isActive());
    session.object("Player").getTransform().position = session.object("Pad Trigger").getTransform().position;
    session.run(30);
    CHECK(session.object("Pad Lamp").isActive());
    session.object("Player").getTransform().position = glm::vec3(0.0f, 0.4f, 9.0f);
    session.run(30);
    CHECK_FALSE(session.object("Pad Lamp").isActive());

    // The third press of the crystal shows the star.
    for (int press = 1; press <= 3; ++press)
    {
        CHECK_FALSE(session.object("Star Visual").isActive());
        session.use("Crystal Button", 0.6f);
    }
    CHECK(session.object("Star Visual").isActive());
    CHECK(log.countAtLeast(rm::LogLevel::Error) == 0);
}
