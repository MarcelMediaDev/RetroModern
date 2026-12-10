// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/ProjectTests.cpp
//  Description: Unit tests for creating projects and the recent projects list.
// =====================================================================================================================

#include "Editor/Project/Project.h"
#include "Editor/Project/RecentProjects.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>

using rm::editor::RecentProjects;

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

} // namespace

TEST_CASE("Creating a project makes its folders, startup scene and project file", "[editor][project]")
{
    const rm::test::TemporaryDirectory directory;
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    scene.createGameObject("Crate");

    const rm::Result<std::filesystem::path> created =
        rm::editor::createProject(directory.path(), "My Game", scene, registry);
    REQUIRE(created);
    const std::filesystem::path root = directory.path() / "My Game";
    CHECK(*created == root / "My Game.rmproject");
    for (const char* folder :
         {"Scenes", "Assets/Models", "Assets/Textures", "Assets/Materials", "Assets/Audio", "Assets/Animations",
          "Scripts/Lua", "Scripts/Visual", "UI", "Prefabs", "ProjectSettings"})
    {
        CHECK(std::filesystem::is_directory(root / folder));
    }

    const rm::Result<rm::ProjectDescriptor> descriptor = rm::loadProject(*created);
    REQUIRE(descriptor);
    CHECK(descriptor->name == "My Game");
    const rm::editor::EditorProject project{.file = *created, .descriptor = *descriptor};
    CHECK(project.startupScenePath() == root / "Scenes" / "Main.rmscene");
    rm::Scene loaded;
    REQUIRE(rm::loadScene(project.startupScenePath(), registry, loaded));
    CHECK(rm::serializeScene(loaded, registry) == rm::serializeScene(scene, registry));
}

TEST_CASE("Projects are not created over other files or with invalid names", "[editor][project]")
{
    const rm::test::TemporaryDirectory directory;
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::Scene scene;

    REQUIRE(rm::writeTextFileAtomically(directory.path() / "Taken" / "notes.txt", "mine"));
    const rm::Result<std::filesystem::path> taken =
        rm::editor::createProject(directory.path(), "Taken", scene, registry);
    REQUIRE_FALSE(taken);
    CHECK_FALSE(std::filesystem::exists(directory.path() / "Taken" / "Scenes"));

    CHECK_FALSE(rm::editor::createProject(directory.path(), "bad/name", scene, registry));
    CHECK_FALSE(rm::editor::createProject("relative/folder", "Game", scene, registry));

    std::filesystem::create_directories(directory.path() / "Empty");
    CHECK(rm::editor::createProject(directory.path(), "Empty", scene, registry));
}

TEST_CASE("Recent projects keep the latest first without duplicates", "[editor][project]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path file = directory.path() / "RecentProjects.txt";
    const std::filesystem::path first = directory.path() / "First" / "First.rmproject";
    const std::filesystem::path second = directory.path() / u8"Zweite Größe" / u8"Zweite.rmproject";

    RecentProjects recent;
    recent.load(file);
    CHECK(recent.entries().empty());
    recent.add(first);
    recent.add(second);
    recent.add(first);
    REQUIRE(recent.entries().size() == 2);
    CHECK(recent.entries()[0] == first);
    CHECK(recent.entries()[1] == second);
    recent.save();

    RecentProjects reloaded;
    reloaded.load(file);
    REQUIRE(reloaded.entries().size() == 2);
    CHECK(reloaded.entries()[0] == first);
    CHECK(reloaded.entries()[1] == second);

    reloaded.remove(first);
    REQUIRE(reloaded.entries().size() == 1);
    CHECK(reloaded.entries()[0] == second);
}

TEST_CASE("Recent projects are limited to the newest entries", "[editor][project]")
{
    RecentProjects recent;
    recent.load({});
    for (std::size_t index = 0; index < RecentProjects::kMaxEntries + 3; ++index)
    {
        recent.add(std::filesystem::path("C:/Projects") / std::to_string(index) / "Game.rmproject");
    }
    REQUIRE(recent.entries().size() == RecentProjects::kMaxEntries);
    CHECK(recent.entries().front() ==
          std::filesystem::path("C:/Projects") / std::to_string(RecentProjects::kMaxEntries + 2) / "Game.rmproject");
}
