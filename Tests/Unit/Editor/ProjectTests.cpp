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
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/TerrainImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Engine/Serialization/TerrainSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cstdlib>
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

namespace
{

rm::GameObject addPath(rm::Scene& scene, rm::geometry::PathProfile profile, const glm::vec3& origin,
                       std::initializer_list<glm::vec3> points, bool closed, bool followGround)
{
    rm::GameObject path = rm::editor::createPathObject(scene, profile, origin);
    auto& params = path.getComponent<rm::PathComponent>();
    params.closed = closed;
    params.followGround = followGround;
    int number = 1;
    for (const glm::vec3& point : points)
    {
        rm::GameObject child = scene.createGameObject("Point " + std::to_string(number++));
        child.setParent(path, false);
        child.getTransform().position = point;
    }
    return path;
}

} // namespace

// Not run with the other tests (hidden by the leading dot). Writes the world-building sample project that ships as
// Projects/Sandbox: set RM_SAMPLE_OUT to the folder that should contain it (the repository's Projects folder) and run
// `rm_tests "[sample]"`. An existing Sandbox folder is replaced.
TEST_CASE("Generate the Sandbox sample project", "[.][sample][editor][project]")
{
    char* output = nullptr;
    std::size_t length = 0;
    REQUIRE(_dupenv_s(&output, &length, "RM_SAMPLE_OUT") == 0);
    REQUIRE(output != nullptr);
    const std::filesystem::path location(output);
    std::free(output);
    std::filesystem::remove_all(location / "Sandbox");

    using rm::geometry::OpeningKind;
    using rm::geometry::PathProfile;
    using rm::geometry::ShapeKind;
    rm::Scene scene;
    rm::editor::createObject(scene, rm::editor::ObjectKind::DirectionalLight, {0.0f, 12.0f, 0.0f}).setName("Sun");
    rm::editor::createGroundObject(scene, {0.0f, 0.0f, 0.0f}).getComponent<rm::ShapeComponent>().size = {26.0f, 0.5f,
                                                                                                         26.0f};
    constexpr float kTop = 0.5f; // the top of the ground

    rm::editor::createShapeObject(scene, ShapeKind::Ramp, {-8.0f, kTop, -8.0f});
    rm::editor::createShapeObject(scene, ShapeKind::Stairs, {-4.0f, kTop, -8.0f});
    rm::editor::createShapeObject(scene, ShapeKind::CurvedRamp, {-9.0f, kTop, -3.0f})
        .getComponent<rm::ShapeComponent>()
        .size = {4.0f, 1.0f, 4.0f};
    rm::editor::createShapeObject(scene, ShapeKind::Arch, {-4.0f, kTop, -3.0f});

    // A small building out of four walls; the south one has a door.
    const glm::quat quarterTurn = glm::angleAxis(glm::half_pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
    const auto wall = [&](const glm::vec3& position, bool turned, OpeningKind opening)
    {
        rm::GameObject object = rm::editor::createShapeObject(scene, ShapeKind::Wall, position);
        object.getComponent<rm::ShapeComponent>().size = {4.0f, 3.0f, 0.3f};
        object.getComponent<rm::ShapeComponent>().opening = opening;
        if (turned)
        {
            object.getTransform().rotation = quarterTurn;
        }
    };
    wall({8.0f, kTop, -10.0f}, false, OpeningKind::None);
    wall({8.0f, kTop, -6.0f}, false, OpeningKind::Door);
    wall({10.0f, kTop, -8.0f}, true, OpeningKind::Window);
    wall({6.0f, kTop, -8.0f}, true, OpeningKind::None);

    addPath(scene, PathProfile::Road, {0.0f, kTop, 0.0f},
            {{-11.0f, 0.0f, 8.0f}, {-3.0f, 0.0f, 6.0f}, {4.0f, 0.0f, 9.0f}, {11.0f, 0.0f, 7.0f}}, false, false);
    addPath(scene, PathProfile::Fence, {0.0f, kTop, 0.0f},
            {{-12.0f, 0.0f, -12.0f}, {12.0f, 0.0f, -12.0f}, {12.0f, 0.0f, 12.0f}, {-12.0f, 0.0f, 12.0f}}, true, false);

    // A hilly terrain beside the platform with a road across it that follows the ground.
    rm::geometry::Heightfield field = rm::geometry::makeFlatHeightfield(64, 1.0f);
    rm::geometry::TerrainBrush raise{.kind = rm::geometry::TerrainBrushKind::Raise, .radius = 12.0f, .strength = 6.0f};
    for (const glm::vec2& centre : {glm::vec2(-8.0f, -6.0f), glm::vec2(10.0f, 8.0f), glm::vec2(4.0f, -14.0f)})
    {
        for (int step = 0; step < 40; ++step)
        {
            rm::geometry::applyTerrainBrush(field, raise, centre, 0.05f);
        }
    }
    const rm::geometry::TerrainBrush smooth{
        .kind = rm::geometry::TerrainBrushKind::Smooth, .radius = 30.0f, .strength = 4.0f};
    for (int step = 0; step < 20; ++step)
    {
        rm::geometry::applyTerrainBrush(field, smooth, {0.0f, 0.0f}, 0.05f);
    }
    const rm::geometry::TerrainBrush rock{
        .kind = rm::geometry::TerrainBrushKind::Paint, .radius = 5.0f, .strength = 1.0f, .softness = 0.0f, .layer = 2};
    rm::geometry::applyTerrainBrush(field, rock, {-8.0f, -6.0f}, 0.1f);
    rm::geometry::TerrainLibrary terrains;
    rm::GameObject terrain = rm::editor::createTerrainObject(scene, terrains, 64, 1.0f, {22.0f, 0.0f, -32.0f});
    const rm::Guid terrainId = terrain.getComponent<rm::TerrainComponent>().terrain;
    addPath(scene, PathProfile::Road, {22.0f, 0.0f, 0.0f},
            {{0.0f, 0.0f, -28.0f}, {16.0f, 0.0f, -14.0f}, {40.0f, 0.0f, 4.0f}, {60.0f, 0.0f, 24.0f}}, false, true);

    const rm::ComponentRegistry registry = makeRegistry();
    const rm::Result<std::filesystem::path> created = rm::editor::createProject(location, "Sandbox", scene, registry);
    REQUIRE(created);
    const std::filesystem::path file = created->parent_path() / "Assets" / "World" / "Terrain-Sandbox.rmterrain";
    REQUIRE(rm::saveTerrain(file, field));
    const rm::AssetMeta meta{.id = terrainId,
                             .importer = std::string(rm::TerrainImporter::kId),
                             .importerVersion = rm::TerrainImporter{}.version()};
    REQUIRE(rm::saveAssetMeta(rm::metaPathFor(file), meta));

    rm::Scene loaded;
    REQUIRE(rm::loadScene(created->parent_path() / "Scenes" / "Main.rmscene", registry, loaded));
}
