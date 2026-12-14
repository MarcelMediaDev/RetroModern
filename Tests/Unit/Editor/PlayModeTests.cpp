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
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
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

} // namespace

TEST_CASE("TNRF completes the six roads and resumes the same book", "[tnrf][scripting][save]")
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
    std::string pumpCheckpoint;
    const auto run = [&](bool resume, bool checkPumps = false)
    {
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
            // Frame counts at 20 Hz. E confirms, T locks on and a dash releases all controls.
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
                    input.setKey(rm::Key::Tab, key.find('T') != std::string::npos);
                    input.setKey(rm::Key::P, key.find('P') != std::string::npos);
                    input.setKey(rm::Key::Backspace, key.find('B') != std::string::npos);
                    input.setKey(rm::Key::LeftShift, key.find('R') != std::string::npos);
                    input.setKey(rm::Key::W, key.find('W') != std::string::npos);
                    input.setKey(rm::Key::S, key.find('S') != std::string::npos);
                    input.setKey(rm::Key::A, key.find('A') != std::string::npos);
                    input.setKey(rm::Key::D, key.find('D') != std::string::npos);
                    const auto next = scripts->takeSceneRequest();
                    if (!next.empty())
                    {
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
        REQUIRE_FALSE(findRoot(scene, "The Incident").isValid());
        REQUIRE_FALSE(findRoot(scene, "The party").isValid());
        play("1 E 2 - 1 E 75 - 1 E 28 - 1 E 2 -");
        if (checkPumps || resume)
        {
            // Existing books now fly through the same miniature as a new game.
            play("65 -");
        }
        if (checkPumps)
        {
            auto works = findRoot(scene, "Under Mere Mart • Overflow");
            REQUIRE(works.isValid());
            REQUIRE(active("Under Mere Mart • Overflow"));
            // Stand still in the flood, retry from the drain, and leave through pause.
            play("1 E 148 - 1 E 2 - 1 P 2 - 1 B 8 -");
            REQUIRE_FALSE(active("Under Mere Mart • Overflow"));
            CHECK(read() == pumpCheckpoint);
            play("1 E 28 - 1 E 67 -");
            REQUIRE(active("Under Mere Mart • Overflow"));
            CHECK(read() == pumpCheckpoint);
            // Cancel once, then explicitly select and confirm the raised seal on this temporary book.
            play("1 P 2 - 1 B 8 - 1 E 28 -");
            REQUIRE(active("Erase seal"));
            play("1 X 1 - 1 E 15 - 1 B 1 -");
            REQUIRE(read() == pumpCheckpoint);
            play("1 X 1 - 1 E 15 - 1 X 1 - 1 E 2 -");
            CHECK_FALSE(std::filesystem::exists(file));
            CHECK_FALSE(active("Erase seal"));
            return;
        }
        if (!resume)
        {
            REQUIRE(findRoot(scene, "Chamber of Memories").isActive());
            REQUIRE(read().starts_with("TNRF1/332/0/"));
            // Let the page dissolve, then stay on the street until the last second of the credits.
            play("65 -");
            REQUIRE(active("The last bus"));
            REQUIRE_FALSE(active("The Incident"));
            play("2080 -");
            REQUIRE(active("The last bus"));
            REQUIRE(read().starts_with("TNRF1/332/0/"));
            play("24 -");
            REQUIRE(read().starts_with("TNRF1/333/0/"));
            REQUIRE_FALSE(findRoot(scene, "Chamber of Memories").isValid());
            REQUIRE(active("The Incident"));
            play("1 E 3 -");
            REQUIRE(read().starts_with("TNRF1/334/0/"));
            play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
            REQUIRE(read().starts_with("TNRF1/334/0/"));
            play("1 E 3 -");
            REQUIRE(findRoot(scene, "The Incident").isActive());
            play("1 E 1 - 108 W 1 E 9 - 1 E 10 - 1 E 3 - 1 E 2 -");
            REQUIRE(read().starts_with("TNRF1/335/0/"));
            // A bare mouse delta must rotate the camera. Opening the map relinquishes capture.
            const auto dialActive = [&](const char* name)
            {
                for (const auto& child : findRoot(scene, "Adventure typography").children())
                {
                    if (child.name() == name)
                    {
                        return child.isActive();
                    }
                }
                return false;
            };
            REQUIRE(scripts->wantsRelativeMouse());
            REQUIRE(dialActive("northDial0"));
            input.beginFrame();
            input.addMouseDelta({-281.25f, 0.0f});
            scripts->update(0.05f, &input);
            play("3 -");
            REQUIRE(dialActive("northDial1"));
            play("1 T 1 -");
            REQUIRE_FALSE(scripts->wantsRelativeMouse());
            play("1 T 2 -");
            REQUIRE(scripts->wantsRelativeMouse());
            REQUIRE(dialActive("northDial0"));
            // Miss the first hoop, fly the whole run and reopen the book with one seal.
            play("49 W 69 A 1 E 8 - 1 E 40 A 1 E 40 - 15 A 25 - 15 S 25 - 15 D 25 - 10 DW 10 D 20 - 10 AW 5 A 25 "
                 "- 15 AS 5 A 20 - 10 AS 30 - 5 DW 20 D 15 - 10 DW 10 D 20 - 10 AW 5 W 25 - 10 AW 30 - 6 - 1 E 2 "
                 "-");
            REQUIRE(read().starts_with("TNRF1/336/0/"));
            play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 49 W 69 D");
            play("1 E 70 - 1 A 3 - 1 W 3 - 1 D 114 - 1 D 3 - 1 S 3 - 1 W 3 - 1 S 3 - 1 A 149 - 1 A 3 - 1 S 3 - 1 "
                 "D 3 - 1 W 3 - 1 S 3 - 1 W 3 - 1 A 6 - 1 E 2 -");
            REQUIRE(read().starts_with("TNRF1/161/0/"));
            // Miss the ferry boards, return to the library, then take the mill path.
            play("55 W 97 D 22 W 1 E 134 - 1 E 2 - 1 P 2 - 1 B 8 -");
            REQUIRE(read().starts_with("TNRF1/161/0/"));
            play("1 E 28 - 1 E 67 - 55 W 97 A 20 W 1 E 23 - 1 E 17 - 1 E 14 - 1 E 3 - 1 E");
            REQUIRE(read().starts_with("TNRF1/162/0/"));
            play("78 W 3 - 1 E 1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
            REQUIRE(read().starts_with("TNRF1/163/0/"));
            play("97 D 61 W 1 E 10 - 1 E 14 - 1 E 3 - 1 E");
            REQUIRE(read().starts_with("TNRF1/167/0/"));
            play("83 A 62 W 39 - 1 E 10 - 1 E 14 - 1 E 3 - 1 E");
            play("159 D 1 E 8 - 1 E 10 - 1 E 14 - 1 E 3 - 1 E");
            REQUIRE(read().starts_with("TNRF1/172/0/"));
            play("76 A 79 W 1 E 3 - 1 E 11 D 100 W 11 A 1 E 3 - 1 E");
            REQUIRE(read().starts_with("TNRF1/174/0/"));
            play("10 W 1 E 2 - 1 E 2 - 1 E 74 W 83 A 1 E 2 - 1 E 2 - 1 E");
            REQUIRE(read().starts_with("TNRF1/41/0/"));
            play("162 D 1 E 2 - 1 E 2 - 1 E 2 - 1 E 79 A 32 W 1 E 2 - 1 E");
            REQUIRE(read().starts_with("TNRF1/43/0/"));
            play("48 - 15 A 75 - 15 D 28 - 15 D 72 - 15 A 91 - 1 E 98 W 1 E 2 - 1 E");
            REQUIRE(read().starts_with("TNRF1/0/1/"));
            play("2 - 1 E 11 W 1 E 14 - 1 E 5 -");
            for (int chapter = 1; chapter <= 7; ++chapter)
            {
                CAPTURE(chapter);
                if (chapter > 1)
                {
                    play("1 E 3 -");
                }
                if (chapter == 6)
                {
                    auto peaks = findRoot(scene, "VI  |  The Mountain of Eternal Delays");
                    REQUIRE(peaks.isValid());
                    REQUIRE(active("VI  |  The Mountain of Eternal Delays"));
                    play("1 E 25 W 1 E 3 - 1 E 13 A 45 W 18 A 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/122/0/"));
                    play("67 W 1 E 9 - 1 E 9 - 1 E 17 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/126/0/"));
                    play("62 D 1 E 3 - 1 E 2 - 1 E 10 - 1 E 10 - 1 E 17 - 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/136/0/"));
                    play("31 A 30 W 1 E 3 - 1 E 3 - 1 E 34 A 1 E 34 W");
                    REQUIRE(read().starts_with("TNRF1/138/0/"));
                    const auto firstDisk = read();
                    play("1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("VI  |  The Mountain of Eternal Delays"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("VI  |  The Mountain of Eternal Delays"));
                    REQUIRE(read() == firstDisk);
                    play("34 A 1 E 34 W 1 E 34 D 1 E 34 D 1 E 34 W 1 E 34 A 1 E 34 A 1 E 34 W 1 E 34 D");
                    REQUIRE(read().starts_with("TNRF1/144/0/"));
                    play("37 W 1 E 3 - 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/6/1/"));
                    play("12 W 8 A 13 - 1 E 10 - 1 E 20 D 12 - 1 E 10 - 1 E 3 - 1 E");
                    play("56 - 1 E 10 - 1 E 10 - 1 E 10 - 1 E 3 - 1 E");
                    play("14 D 14 W 1 E 3 - 1 E 28 A 1 E 3 - 1 E 14 - 1 E 8 -");
                    REQUIRE(read().starts_with("TNRF1/7/0/"));
                    REQUIRE_FALSE(active("VI  |  The Mountain of Eternal Delays"));
                    continue;
                }
                if (chapter == 5)
                {
                    auto lake = findRoot(scene, "V  |  The Quiet Place");
                    REQUIRE(lake.isValid());
                    REQUIRE(active("V  |  The Quiet Place"));
                    // Mismatch two bowls, finish both tables with reloads, then replay a missed step.
                    play("1 E 27 W 1 E 3 - 1 E 35 A 1 E 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/304/0/"));
                    play("1 E 2 - 40 W 40 A 1 E 2 - 1 E 2 - 1 E 1 D 1 E 24 - 1 A 2 - 1 E 2 - 1 D 1 - 1 D 1 - 1 S 1 - 1 E 2 - 1 A 1 - 1 W 1 - 1 E 2 - 1 D 1 - 1 D 1 - 1 S 1 - 1 E 2 - 1 A 1 - 1 W 1 - 1 E 2 - 1 A 1 - 1 A 1 - 1 S 1 - 1 E 2 - 1 A 1 - 1 A 1 - 1 W 1 - 1 E 2 - 1 D 1 - 1 S 1 - 1 E 2 - 1 W 1 - 1 E 2 - 1 D 1 - 1 D 1 - 1 S 1 - 1 E 2 - 17 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/305/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 80 D 1 E 2 - 1 E 6 - 1 E 27 - 1 E 27 - 1 E 27 - 1 E 20 - 1 E 13 - 1 E 27 - 1 E 41 - 1 E 34 - 1 E 27 - 1 E 13 - 1 E 27 - 1 E 13 - 1 E 18 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/307/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 40 A 32 W 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/309/0/"));
                    play("1 E 2 - 1 D 3 - 1 T 2 - 1 E 2 - 1 A 10 - 1 W 10 - 1 D 10 - 1 W 10 - 1 W 10 -");
                    REQUIRE(read().starts_with("TNRF1/310/0/"));
                    play("1 E 2 - 1 D 10 - 1 D 10 - 1 A 10 - 1 W 10 - 1 A 10 -");
                    REQUIRE(read().starts_with("TNRF1/311/0/"));
                    play("1 E 2 - 1 A 10 - 1 A 10 - 1 D 10 - 1 W 10 - 1 D 10 -");
                    REQUIRE(read().starts_with("TNRF1/312/0/"));
                    play("1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/92/0/"));
                    // Play a wrong note, hear the tune again, then finish it.
                    play("28 D 18 W 1 E 21 D 1 E 2 - 1 T 2 - 1 E 21 A 1 E 21 A 1 E 42 D 1 E 21 A 1 E");
                    REQUIRE(read().starts_with("TNRF1/93/0/"));
                    play("3 - 1 E 13 W 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/94/0/"));
                    play("42 W 37 A 1 E 50 - 1 E 20 W 76 D 82 W 55 - 1 E 14 -");
                    REQUIRE(read().starts_with("TNRF1/110/0/"));
                    const auto feather = read();
                    play("1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("V  |  The Quiet Place"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("V  |  The Quiet Place"));
                    REQUIRE(read() == feather);
                    play("19 W 24 A 13 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/111/0/"));
                    play("52 D 45 W 22 - 1 E 48 A 52 W 19 - 1 E 20 D 46 W 1 E 3 -");
                    REQUIRE(read().starts_with("TNRF1/329/0/"));
                    // Ask the koi, undo a stroke through two pearls, and ride all three currents.
                    play("1 E 2 - 1 E 4 - 1 W 40 - 1 R 3 - 1 W 37 - 1 A 18 - 1 S 22 - 1 D 33 - 1 W 22 - 1 A 29 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/330/0/"));
                    play("1 E 2 - 1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
                    REQUIRE(read().starts_with("TNRF1/330/0/"));
                    play("1 E 2 - 1 W 37 - 1 S 37 - 1 A 29 - 1 W 18 - 1 D 37 - 1 S 18 - 1 D 22 - 1 W 22 - 1 A 18 - 1 W 29 - 1 A 26 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/331/0/"));
                    play("1 E 2 - 1 W 29 - 1 W 22 - 1 D 18 - 1 D 26 - 1 A 26 - 1 S 33 - 1 D 26 - 1 A 29 - 1 W 26 - 1 A 26 - 1 A 18 - 1 W 22 - 1 D 22 - 1 S 22 - 1 D 22 - 1 W 22 - 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/114/0/"));
                    play("31 W 17 D 1 E 16 W 34 A 15 W 1 E 17 W 27 D 19 W 1 E");
                    REQUIRE(read().starts_with("TNRF1/117/0/"));
                    play("15 W 10 A 5 W");
                    REQUIRE(read().starts_with("TNRF1/5/1/"));
                    play("1 E 10 D 69 - 1 E 80 - 1 E 80 - 1 E 10 A 30 W 1 E 3 - 1 E 14 - 1 E 8 -");
                    REQUIRE(read().starts_with("TNRF1/6/0/"));
                    REQUIRE_FALSE(active("V  |  The Quiet Place"));
                    continue;
                }
                if (chapter == 4)
                {
                    auto rift = findRoot(scene, "IV  |  The River of Blame");
                    REQUIRE(rift.isValid());
                    REQUIRE(active("IV  |  The River of Blame"));
                    play("1 E 18 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/267/0/"));
                    play("2 - 1 E 62 A 1 E 28 W 1 E 31 D 1 E 28 W 1 E 31 A 1 E 27 W 1 E 22 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/268/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 31 D 28 W 1 E 31 D 1 E 28 W 1 E 31 A 1 E 27 W 1 E 31 D 1 E 22 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/270/0/"));
                    play("62 A 1 E 11 A 19 - 11 D 18 - 11 D 18 - 11 A 19 - 11 D 18 - 22 A 7 - 11 D 18 - 11 A 19 -");
                    REQUIRE(read().starts_with("TNRF1/271/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 1 E 11 D 33 - 11 A 4 - 11 A 18 - 11 D 4 - 11 D 18 - 11 A 7 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/81/0/"));
                    // Lose a tower, restart the wave and then redirect the blue defence.
                    play("110 - 1 E 31 A 1 E 11 - 1 E 11 - 1 E 31 D 1 E 49 - 31 D 1 E 60 -");
                    REQUIRE(read().starts_with("TNRF1/82/0/"));
                    play("1 E 31 D 1 E 11 - 1 E 11 - 1 E 31 A 1 E 18 - 1 E 11 - 1 E 31 A 1 E 11 - 1 E 11 - 1 E 36 -");
                    REQUIRE(read().starts_with("TNRF1/272/0/"));
                    play("1 E 2 - 1 E 31 A 138 - 62 D 94 - 38 - 1 E 62 A 52 -");
                    REQUIRE(read().starts_with("TNRF1/273/0/"));
                    play("1 E 51 W 31 A 1 E 56 - 48 S");
                    REQUIRE(read().starts_with("TNRF1/274/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 51 W 31 D 1 E 56 - 48 S 1 E");
                    REQUIRE(read().starts_with("TNRF1/83/0/"));
                    play("60 W 24 A 1 E");
                    REQUIRE(read().starts_with("TNRF1/276/0/"));
                    play("2 - 1 E 5 W 1 R 2 - 1 T 2 - 5 W 5 A 5 W 5 D 5 D 5 S 5 D 5 W 5 W 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/277/0/"));
                    play("5 D 5 W 5 W 5 A 5 A 5 S 5 A 5 W 5 W 5 D 5 W 5 W 5 D 5 D 5 S 5 S 5 W 5 W 5 A 5 A 5 S 5 S 5 S 5 D 5 D 5 S 5 D 5 W 5 W 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/278/0/"));
                    play("5 D 5 W 5 A 5 A 5 A 5 D 5 D 5 W 5 W 5 D 5 D 5 S 5 D 5 W 5 W 5 S 5 A 5 A 5 A 5 A 5 A 5 S 5 A 5 S 5 W 5 W 5 W 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/288/0/"));
                    play("2 - 1 E 39 - 11 A 25 - 1 E 60 - 11 D 25 - 1 E 57 - 11 A 24 - 1 E 31 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/84/0/"));
                    const auto westSeal = read();
                    play("1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("IV  |  The River of Blame"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("IV  |  The River of Blame"));
                    REQUIRE(read() == westSeal);
                    play("6 S 24 D 1 E");
                    REQUIRE(read().starts_with("TNRF1/285/0/"));
                    play("2 - 1 E 5 A 5 A 5 W 5 D 5 D 5 D 5 W 5 W 5 A 5 A 5 A 5 W 5 W 5 D 5 D 5 D 5 D 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/286/0/"));
                    play("5 D 5 W 5 D 5 S 5 D 5 W 5 W 5 A 5 A 5 W 5 A 5 W 5 A 5 S 5 A 5 S 5 A 5 W 5 W 5 D 5 W 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/287/0/"));
                    play("5 W 5 A 5 W 5 A 5 W 5 A 5 W 5 W 5 D 5 D 5 S 5 S 5 D 5 S 5 D 5 S 5 S 5 D 5 D 5 W 5 W 5 W 5 W 5 A 5 S 5 A 5 W 5 A 5 W 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/291/0/"));
                    play("2 - 1 E 16 A 16 W 24 - 1 R 60 - 1 E 35 D 1 W 42 - 1 R 55 - 1 E 16 A 1 W 57 - 1 R 53 - 1 E 32 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/86/0/"));
                    play("4 - 1 E 21 W 2 -");
                    // Descend, rouse the keeper and visit Red before Blue. Reopen each completed station.
                    REQUIRE(read().starts_with("TNRF1/292/0/"));
                    play("1 E 3 - 32 D 32 W 32 A 32 A 1 E 12 - 32 W 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/293/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
                    play("1 E 12 - 32 S 1 E 12 - 1 E 12 - 1 E 12 - 32 D 32 D 32 W 2 - 1 E 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/294/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
                    play("1 E 2 - 1 E 12 - 1 E 12 - 32 W 1 E 12 - 32 W 32 A 1 E 12 - 32 W 32 A 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/295/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
                    play("1 E 12 - 32 D 1 E 12 - 1 E 12 - 1 E 12 - 32 S 32 D 32 D 1 E 12 - 32 D 32 W 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/297/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 -");
                    play("32 S 32 A 32 W 1 E 12 - 1 E 12 - 32 W 32 A 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/4/1/"));
                    // Return four jewels, try a hint and undo, resume the third appeal and return with the flag.
                    play("1 E 69 - 1 E 32 - 24 A 45 - 1 E 32 - 52 D 17 - 1 E 32 - 28 A 41 - 1 E 34 -");
                    REQUIRE(read().starts_with("TNRF1/299/0/"));
                    play("1 E 2 - 1 T 5 W 1 R 6 - 1 T 2 - 5 W 5 D 5 D 5 W 5 W 5 W 5 A 5 W 20 -");
                    REQUIRE(read().starts_with("TNRF1/300/0/"));
                    play("5 D 5 D 5 W 5 W 5 W 5 D 5 W 5 A 5 A 5 A 5 W 5 W 5 W 20 -");
                    REQUIRE(read().starts_with("TNRF1/301/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 5 D 5 D 5 W 5 W 5 W 5 W 5 A 5 A 5 A 5 S 5 S 5 D 5 D 5 D 5 W 5 W 5 W 5 W 20 -");
                    REQUIRE(read().starts_with("TNRF1/302/0/"));
                    play("1 E 2 - 12 S 24 A 1 E 7 - 24 W 1 E 7 - 48 D 1 E 7 - 24 S 1 E 7 - 12 W 24 A 21 W 3 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/303/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 25 W 1 E 2 - 1 E 12 -");
                    REQUIRE(read().starts_with("TNRF1/5/0/"));
                    REQUIRE_FALSE(active("IV  |  The River of Blame"));
                    continue;
                }
                if (chapter == 3)
                {
                    play("1 E 20 W 38 A 1 E 2 - 1 E 1 D 1 - 1 D 1 E 1 A 1 E 1 D 1 - 1 D 1 E 2 - 1 E 1 D 1 E 23 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/61/0/"));
                    play("38 D 36 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/62/0/"));
                    // Drop through the unlit branch, then recover at the mirror.
                    play("30 W 9 A 27 - 24 W 27 D 27 A 1 E 9 - 14 A 28 W 1 E 9 - 28 D 28 W 14 A 68 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/64/0/"));
                    play("10 D 21 W 1 E 21 A 14 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/65/0/"));
                    play("23 D 3 W 1 E 26 A 18 W 1 E 2 - 1 E 24 D 14 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/66/0/"));
                    // Reopen the split aisle, then move both readers independently.
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 1 T 10 D 7 W 2 - 1 T 10 D 25 W 2 - 1 T 10 A 14 W 2 - 1 T 24 A 10 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/67/0/"));
                    play("19 W 34 D 16 W 1 E 2 - 1 E 28 A 1 E 28 A 28 W 1 E 27 W 1 E 2 - 1 E");
                    play("21 W 1 E 17 W 17 D 1 E 31 S 21 D 1 E 21 W 1 E 26 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/70/0/"));
                    play("2 - 1 E 28 D 1 E 28 S 1 E 28 D 1 E 28 W 1 E 27 W 1 E 2 - 1 E");
                    play("17 A 24 - 1 E 34 D 18 - 1 E 17 A 32 - 1 E 17 A 29 - 1 E 17 D 26 - 1 E 26 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/72/0/"));
                    play("55 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/73/0/"));
                    play("1 W 16 - 1 D 16 - 1 W 10 - 1 D 10 - 1 W 22 - 1 A 10 - 1 S 10 - 1 A 34 - 1 W 10 - 1 D 22 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/74/0/"));
                    // Lose a move, reset the parcel and reopen the same volume from the library.
                    auto store = findRoot(scene, "The Cold Store");
                    REQUIRE(store.isValid());
                    REQUIRE(active("The Cold Store"));
                    const auto secondParcel = read();
                    play("1 A 24 - 1 E 2 - 1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("The Cold Store"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("The Cold Store"));
                    REQUIRE(read() == secondParcel);
                    play("1 A 22 - 1 W 10 - 1 D 16 - 1 W 10 - 1 A 10 - 1 W 22 - 1 S 34 - 1 A 10 - 1 W 10 - 1 D 16 - 1 W 10 - 1 D 10 - 1 W 10 - 1 D 22 - 1 W 22 - 1 S 28 - 1 A 10 - 1 W 22 - 1 A 16 - 1 W 10 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/3/1/"));
                    play("17 D 1 E 3 - 1 E 10 W 4 A 40 - 13 A 61 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/265/0/"));
                    play("1 E 3 - 1 E 17 A 35 - 1 E 34 D 31 - 1 E 34 A 28 - 1 E 51 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/266/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - "
                         "1 E 17 A 1 E 3 - 1 E 3 D 21 W 52 - 1 E 10 A 17 S 67 - 1 E 17 D 24 W 47 - 1 E 61 - 1 E 14 - 1 E 3 -");
                    REQUIRE(read().starts_with("TNRF1/4/0/"));
                    continue;
                }
                if (chapter == 2)
                {
                    play("1 E 62 D 9 W 1 E 2 - 1 E 19 W 1 E 2 - 1 E 24 W 34 A 18 W 41 D 7 W 1 E 2 - 1 E 37 W 41 A 120 -");
                    REQUIRE(read().starts_with("TNRF1/252/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 62 A 9 W 1 E 2 - 1 E 37 D 46 W 46 A 58 W 43 D 140 -");
                    REQUIRE(read().starts_with("TNRF1/253/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 21 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/254/0/"));
                    play("25 W 15 A 34 W 37 A 18 S 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/255/0/"));
                    // Trap the triangle against the other child, try the blocked push and undo before solving.
                    play("1 A 5 - 1 A 5 - 1 A 5 - 1 W 5 - 1 W 5 - 1 W 5 - 1 D 5 - 1 D 1 E 12 - 1 E 12 - 1 R 9 - "
                         "1 A 5 - 1 S 5 - 1 S 5 - 1 S 5 - 1 D 5 - 1 D 5 - 1 D 5 -");
                    play("1 W 5 - 1 W 5 - 1 A 5 - 1 W 1 E 12 - 1 S 5 - 1 D 5 - 1 D 5 - 1 W 1 E 12 - 1 A 5 - 1 W 5 - "
                         "1 A 1 E 12 - 1 S 5 - 1 A 5 - 1 W 1 E 12 - 1 D 5 - 1 W 5 - 1 A 1 E 12 - 1 S 5 - 1 D 5 - 1 D 5 - 1 D 1 E 12 - "
                         "1 S 5 - 1 D 5 - 1 W 1 E 12 - 1 A 5 - 1 W 5 - 1 D 1 E 12 - 4 - 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/46/0/"));
                    play("18 W 110 D 18 S 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/258/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 1 A 5 - 1 A 5 - 1 A 5 - 1 W 1 E 22 - 1 A 5 - 1 W 5 - 1 D 1 E 22 - 1 D 5 - "
                         "1 D 5 - 1 S 5 - 1 D 5 - 1 D 5 - 1 D 5 - 1 W 1 E 22 - 1 W 5 - 1 A 5 - 1 W 5 - 1 W 5 - 1 A 5 - 1 A 5 - 1 W 5 - "
                         "1 A 5 - 1 A 5 - 1 S 1 E 22 - 1 A 5 - 1 S 5 - 1 D 1 E 22 - 4 - 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/48/0/"));
                    // The reloaded mowers start their patrol from the original phase.
                    play("18 W 21 A 62 W 21 D 17 W 58 A 15 W 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/50/0/"));
                    play("31 W 41 A 1 E 2 - 1 E 82 D 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/53/0/"));
                    play("41 A 52 W 34 A 1 E 2 - 1 E 75 D 1 E 2 - 1 E 7 A 41 W 7 D 1 E 33 A 1 E 2 - 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/57/0/"));
                    play("11 A 23 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/259/0/"));
                    play("62 W 1 E 2 - 1 E 50 A 2 - 1 E 15 A 23 - 1 E 10 - 14 W 38 - 1 E 10 - 28 S 24 - 1 E 28 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/260/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 1 T 3 - 1 T 2 -");
                    play("55 D 16 S 1 D 1 R 10 D 32 W 1 D 1 R 10 D 1 E 2 - 1 E 1 A 1 R 10 A 32 S 1 A 1 R 10 A 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/262/0/"));
                    play("16 W 55 A 1 E 2 - 1 E 63 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/2/1/"));
                    play("20 W 14 A 13 - 14 D 37 - 14 D 22 - 14 A 27 - 9 S 14 A 34 - 1 E 41 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/263/0/"));
                    play("20 W 14 A 1 E 28 D 1 E 9 S 77 - 14 A 37 - 1 E 41 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/264/0/"));
                    play("1 P 2 - 1 B 8 - 1 E 28 - 1 E 67 - 1 E 40 - 1 W 1 R 8 - 13 S 34 - 1 W 1 R 8 - 13 S 34 - 1 W 1 R 8 - 14 D 58 - 1 E 41 - 1 E 13 - 1 E 3 -");
                    REQUIRE(read().starts_with("TNRF1/3/0/"));
                    continue;
                }
                play("1 E 10 W 1 E 3 - 1 E");
                if (chapter == 1)
                {
                    auto coach = findRoot(scene, "I  |  The Number 23");
                    REQUIRE(coach.isValid());
                    REQUIRE(active("I  |  The Number 23"));
                    REQUIRE(read().starts_with("TNRF1/175/0/"));
                    play("3 - 1 E 81 W 1 E 7 - 1 E 7 - 1 E 2 D 5 - 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/176/0/"));
                    // Wait in the flood, retry, then restore the handle from the same book.
                    play("5 W 372 - 1 E 3 - 1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("I  |  The Number 23"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("I  |  The Number 23"));
                    REQUIRE(read().starts_with("TNRF1/176/0/"));
                    play("5 A 48 W 10 D 18 W 10 A 50 W 1 E 3 - 1 E");
                    REQUIRE_FALSE(active("I  |  The Number 23"));
                    REQUIRE(read().starts_with("TNRF1/10/0/"));
                    // Take the scanner, sound the west bell, raise the tide, sound the east bell.
                    play("3 - 1 E 41 A 1 E 2 - 1 E 2 - 1 E 2 - 1 E 85 W 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/12/0/"));
                    play("44 S 34 D 1 E 2 - 1 E 48 D 41 W 1 E 2 - 1 E 41 A 34 W 1 E");
                    auto canal = findRoot(scene, "I  |  Lantern Cut");
                    REQUIRE(canal.isValid());
                    REQUIRE(active("I  |  Lantern Cut"));
                    REQUIRE(read().starts_with("TNRF1/180/0/"));
                    // Match both chapel calls, then reopen the book with Mabel aboard.
                    play("3 - 1 E 92 A 57 W 7 - 1 E 61 - 1 A 4 - 1 D 4 - 1 W 88 - 1 W 4 - 1 A 4 - 1 W 4 - 1 D 4 - 1 A 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/181/0/"));
                    play("1 P 2 - 1 B 8 -");
                    REQUIRE_FALSE(active("I  |  Lantern Cut"));
                    play("1 E 28 - 1 E 67 -");
                    REQUIRE(active("I  |  Lantern Cut"));
                    REQUIRE(read().starts_with("TNRF1/181/0/"));
                    // Winch the basket, jam the searchlight and leave by the loading bay.
                    play("92 D 57 W 8 - 1 E 19 - 1 E 17 - 1 E 15 - 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/183/0/"));
                    play("19 A 110 W 36 A 1 E 38 A 7 - 1 E 3 - 1 E 3 - 1 E 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/187/0/"));
                    play("29 D 59 W 29 A 8 - 1 E 3 - 1 E");
                    REQUIRE_FALSE(active("I  |  Lantern Cut"));
                    REQUIRE(read().starts_with("TNRF1/200/0/"));
                    // Tea, biscuits, house number. A bad scan must leave the ledger alone.
                    play("3 - 1 E 2 - 1 E 2 - 1 E 7 A 20 W 24 A 1 E 21 - 1 E 18 -");
                    REQUIRE(read().starts_with("TNRF1/200/0/"));
                    play("1 D 9 - 1 D 9 - 1 E 25 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/201/0/"));
                    play("31 D 34 W 10 D 1 E 14 - 1 D 10 - 1 E 22 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/202/0/"));
                    play("10 D 34 S 11 D 1 E 14 - 1 A 10 - 1 E 22 - 1 E 2 - 1 E 2 - 1 E 24 A 18 S 7 A 3 -");
                    REQUIRE(read().starts_with("TNRF1/15/0/"));
                    // Route the trolley to the shutter and ride the lift.
                    play("11 W 1 E 33 - 5 A 10 W 16 A 33 W 1 E 38 W 1 E 1 - 1 E "
                         "42 D 1 E 38 S 1 E 20 D 12 - 1 E 2 - 1 E 3 - 1 E 2 - 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/220/0/"));
                    // The float only stops against a piling or wall. Reach both pumps before leaving.
                    play("1 A 13 - 1 W 40 - 1 A 13 - 1 S 13 - 1 E 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/221/0/"));
                    play("1 D 27 - 1 S 13 - 1 A 20 - 1 W 20 - 1 D 13 - 1 W 13 - 1 D 27 - 1 S 40 - "
                         "1 A 13 - 1 W 13 - 1 E 2 - 1 E 2 -");
                    REQUIRE(read().starts_with("TNRF1/223/0/"));
                    play("1 D 13 - 1 W 33 - 1 A 27 - 1 E 3 - 1 E 3 - 1 E 5 -");
                    REQUIRE(read().starts_with("TNRF1/17/0/"));
                    play("17 W 1 E 17 A 1 E 17 W 1 E 1 - 1 E 17 D 1 E 17 D 1 E 17 W 1 E 1 - 1 E 17 A 1 E 2 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/18/0/"));
                    pumpCheckpoint = read();
                    play("6 W 1 E 2 - 1 E 20 W 14 A 30 W 28 D 30 W 28 A 30 W 14 D 3 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/1/1/"));
                    // Reverse three charges, then read the three seals on the whirlpool.
                    play("3 - 1 E 19 W 2 - 1 E 1 T 30 - 1 E 10 - 1 E 3 - 1 E 2 - 1 A 34 - 1 E 30 - "
                         "1 D 8 - 1 D 29 - 1 E 28 - 1 A 36 - 1 E 33 - 1 E 13 A 14 W 58 - 1 E 10 - "
                         "1 E 3 - 1 E 31 - 1 E 54 - 1 E 50 - 1 E 14 - 1 E 13 D 24 W 49 - 1 E 10 - 1 E");
                    REQUIRE(read().starts_with("TNRF1/240/0/"));
                    play("2 - 1 E 10 D 12 W 1 E 7 - 1 E 16 A 16 W 1 E 4 - 1 E 13 - 1 E 3 -");
                    REQUIRE(read().starts_with("TNRF1/2/0/"));
                    continue;
                }
                REQUIRE(chapter == 7);
                auto vault = findRoot(scene, "VII  |  The Seventh Voice");
                REQUIRE(vault.isValid());
                REQUIRE(active("VII  |  The Seventh Voice"));
                play("2 - 1 E 29 W 1 E 3 - 1 E");
                REQUIRE(read().starts_with("TNRF1/151/0/"));
                play("2 - 1 E 33 W 17 A 21 W 17 D 24 W 3 - 1 E 16 W 11 A 1 E 22 D 1 E 2 - 1 E 2 - 1 E");
                REQUIRE(read().starts_with("TNRF1/153/0/"));
                play("3 - 1 E 11 A 31 W 3 - 1 E 30 W 78 - 26 W 1 E 3 - 1 E");
                REQUIRE(read().starts_with("TNRF1/155/0/"));
                play("2 - 1 E 57 - 14 A 1 E 45 - 28 D 1 E 31 - 14 A 1 E 45 - 3 - 1 E");
                REQUIRE(read().starts_with("TNRF1/156/0/"));
                const auto recording = read();
                play("1 P 2 - 1 B 8 -");
                REQUIRE_FALSE(active("VII  |  The Seventh Voice"));
                play("1 E 28 - 1 E 67 - 1 E");
                REQUIRE(active("VII  |  The Seventh Voice"));
                REQUIRE(read() == recording);
                play("7 W 1 E 14 A 1 E 28 D 1 E 14 A 1 E 3 - 1 E 11 W 1 E 3 - 1 E");
                REQUIRE(read().starts_with("TNRF1/7/1/"));
                play("2 - 1 E 17 A 28 W 3 - 1 E 21 A 21 W 1 E 42 D 17 - 1 E 3 - 1 E");
                play("21 W 46 - 18 W 3 - 1 E 14 D 11 W 25 - 1 E 28 A 22 - 1 E 3 - 1 E");
                play("21 W 1 E 14 A 1 E 28 D 1 E 3 - 1 E 14 A 21 W 1 E 32 D 1 E 16 A 14 W 1 E");
                play("3 - 1 E 14 - 1 E 320 -");
                CHECK_FALSE(active("VII  |  The Seventh Voice"));
                CHECK(findRoot(scene, "Home  |  A second dawn").isActive());
            }
        }
        CHECK(findRoot(scene, "The castle road").isActive());
        CHECK_FALSE(active("The Incident"));
        CHECK_FALSE(findRoot(scene, "The party").isActive());
        CHECK(read().starts_with("TNRF1/8/0/"));
    };
    run(false);
    run(true);
    {
        std::ofstream restore(file, std::ios::binary);
        REQUIRE(restore);
        restore << pumpCheckpoint;
    }
    run(true, true);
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
    play.update(0.1f);
    play.update(0.1f);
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
