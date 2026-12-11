// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseTests.cpp
//  Description: The generator of Projects/Showcase (a hidden test, `rm_tests "[showcase]"`) and the checks that the
//               shipped project loads and plays.
// =====================================================================================================================

#include "Engine/Assets/TerrainImporter.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/ProjectSerializer.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Engine/Serialization/TerrainSerializer.h"
#include "Tests/Showcase/ShowcaseBuilder.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

} // namespace

// Not run with the other tests (hidden by the leading dot). Writes everything of Projects/Showcase except its Lua
// scripts, which are written by hand: the scene, the terrain, the pictures, sounds, models, materials and the visual
// graphs. Run `rm_tests "[showcase]"` after changing the generator or the assets.
TEST_CASE("Generate the Showcase project", "[.][showcase]")
{
    const std::filesystem::path project = RM_SHOWCASE_PROJECT_DIR;
    for (const char* folder : {"Assets", "Scenes"})
    {
        std::filesystem::remove_all(project / folder);
    }
    for (const char* folder : {"Scripts/Lua", "Prefabs", "UI", "ProjectSettings", "Assets/Animations"})
    {
        std::filesystem::create_directories(project / folder);
    }

    const rm::showcase::Assets assets = rm::showcase::writeAssets(project);
    rm::Scene scene;
    rm::geometry::TerrainLibrary terrains;
    const rm::showcase::World world = rm::showcase::buildWorld(scene, terrains, assets);
    rm::showcase::writeGraphs(project, assets);

    const rm::ComponentRegistry registry = makeRegistry();
    REQUIRE(rm::saveScene(project / "Scenes" / "Main.rmscene", scene, registry));
    REQUIRE(rm::saveProject(project / "Showcase.rmproject",
                            rm::ProjectDescriptor{.name = "Showcase", .startupScene = "Scenes/Main.rmscene"}));
    const std::filesystem::path terrainFile = project / "Assets" / "World" / "Terrain-Showcase.rmterrain";
    REQUIRE(rm::saveTerrain(terrainFile, world.heightfield));
    REQUIRE(rm::saveAssetMeta(rm::metaPathFor(terrainFile), rm::AssetMeta{.id = world.terrain,
                                                                           .importer = std::string(rm::TerrainImporter::kId),
                                                                           .importerVersion = rm::TerrainImporter{}.version()}));

    rm::Scene loaded;
    REQUIRE(rm::loadScene(project / "Scenes" / "Main.rmscene", registry, loaded));
}
