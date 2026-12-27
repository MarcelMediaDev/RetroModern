// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Serialization/ProjectSerializerTests.cpp
//  Description: Tests of rm.project files: the version 1 fixture, deterministic output, validation of names and
//               startup scenes, unknown fields and newer versions.
// =====================================================================================================================

#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/ProjectSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>

namespace
{

std::filesystem::path fixture()
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / "rm.project" / "v1.json";
}

std::string projectText(std::string_view name, std::string_view startupScene, std::string_view extra = {})
{
    return std::format(R"({{"format": "rm.project", "version": 1, "data": {{"name": "{}", "startupScene": "{}"{}}}}})",
                       name, startupScene, extra);
}

} // namespace

TEST_CASE("Version 1 project files migrate without changing presentation", "[serialization][project]")
{
    rm::Result<std::string> text = rm::readTextFile(fixture());
    REQUIRE(text);
    // A checkout may have turned the fixture's line endings into CRLF.
    std::erase(*text, '\r');
    const rm::Result<rm::ProjectDescriptor> project = rm::deserializeProject(*text, "v1.json");
    REQUIRE(project);
    CHECK(project->name == "Sandbox");
    CHECK(project->startupScene == "Scenes/Main.rmscene");
    CHECK(project->defaultRenderPreset.empty());
    const auto upgraded = rm::serializeProject(*project);
    auto again = rm::deserializeProject(upgraded, "upgraded");
    REQUIRE(again);
    CHECK(rm::serializeProject(*again) == upgraded);
    CHECK_FALSE(rm::deserializeProject(projectText("Game", "Main.rmscene", R"(, "defaultRenderPreset": 7)"), "bad"));
}

TEST_CASE("Projects are saved and loaded from files", "[serialization][project]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path file = directory.path() / "Game.rmproject";
    const rm::ProjectDescriptor project{.name = "Game", .startupScene = "Scenes/Levels/First.rmscene",
                                        .defaultRenderPreset = "PS1 Widescreen"};
    REQUIRE(rm::saveProject(file, project));
    const rm::Result<rm::ProjectDescriptor> loaded = rm::loadProject(file);
    REQUIRE(loaded);
    CHECK(loaded->name == project.name);
    CHECK(loaded->defaultRenderPreset == project.defaultRenderPreset);
    CHECK(loaded->startupScene == project.startupScene);
    CHECK_FALSE(rm::loadProject(directory.path() / "Missing.rmproject"));
}

TEST_CASE("Project names must also work as file names", "[serialization][project]")
{
    CHECK(rm::projectNameProblem("My Game 2").empty());
    CHECK(rm::projectNameProblem("Ünïcode").empty());
    CHECK_FALSE(rm::projectNameProblem("").empty());
    CHECK_FALSE(rm::projectNameProblem(" Padded").empty());
    CHECK_FALSE(rm::projectNameProblem("Dot.").empty());
    CHECK_FALSE(rm::projectNameProblem("a/b").empty());
    CHECK_FALSE(rm::projectNameProblem("what?").empty());
    CHECK_FALSE(rm::projectNameProblem("tab\there").empty());
    CHECK_FALSE(rm::projectNameProblem(std::string(65, 'x')).empty());
    CHECK(rm::projectNameProblem(std::string(64, 'x')).empty());
}

TEST_CASE("Startup scenes must be scene files inside the project", "[serialization][project]")
{
    CHECK(rm::startupScenePathProblem("Scenes/Main.rmscene").empty());
    CHECK(rm::startupScenePathProblem("Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("").empty());
    CHECK_FALSE(rm::startupScenePathProblem("/Scenes/Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("C:/Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("Scenes\\Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("../Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("Scenes/./Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("Scenes//Main.rmscene").empty());
    CHECK_FALSE(rm::startupScenePathProblem("Scenes/Main.txt").empty());
    CHECK_FALSE(rm::startupScenePathProblem("Scenes/.rmscene").empty());
}

TEST_CASE("Broken project files report where the problem is", "[serialization][project]")
{
    const auto messageOf = [](const std::string& text)
    {
        const rm::Result<rm::ProjectDescriptor> project = rm::deserializeProject(text, "Bad.rmproject");
        REQUIRE_FALSE(project);
        return project.error().message;
    };
    CHECK(messageOf(projectText("", "Scenes/Main.rmscene")).starts_with("Bad.rmproject: /data/name:"));
    CHECK(messageOf(projectText("Game", "../Main.rmscene")).starts_with("Bad.rmproject: /data/startupScene:"));
    CHECK(messageOf(R"({"format": "rm.project", "version": 1, "data": {"name": "Game"}})")
              .starts_with("Bad.rmproject: /data/startupScene:"));
    CHECK(messageOf(R"({"format": "rm.scene", "version": 1, "data": {}})").starts_with("Bad.rmproject: /format:"));

    const rm::Result<rm::ProjectDescriptor> newer = rm::deserializeProject(
        R"({"format": "rm.project", "version": 3, "data": {"name": "Game", "startupScene": "Main.rmscene"}})", "New");
    REQUIRE_FALSE(newer);
    CHECK(newer.error().code == rm::ErrorCode::Unsupported);
}

TEST_CASE("Unknown project fields are ignored with a warning", "[serialization][project]")
{
    rm::test::LogCapture log;
    const rm::Result<rm::ProjectDescriptor> project =
        rm::deserializeProject(projectText("Game", "Main.rmscene", R"(, "future": 1)"), "Future.rmproject");
    REQUIRE(project);
    CHECK(project->name == "Game");
    CHECK(log.countAtLeast(rm::LogLevel::Warn) == 1);
}
