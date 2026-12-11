// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/AssetCatalogTests.cpp
//  Description: Unit tests for what the Asset Browser and the inspector's resource pickers list: resource choices
//               and their names, the parts of an asset, and asset folders.
// =====================================================================================================================

#include "Editor/Assets/AssetCatalog.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace editor = rm::editor;

namespace
{

const rm::Guid kBox(40, 1);
const rm::Guid kLid(40, 2);
const rm::Guid kUnnamedMesh(40, 3);
const rm::Guid kWood(40, 4);
const rm::Guid kWoodTexture(40, 5);
const rm::Guid kCrate(40, 6);

void writeFile(const std::filesystem::path& path, std::string_view text)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream << text;
}

std::vector<std::string> names(const std::vector<editor::ResourceChoice>& choices)
{
    std::vector<std::string> result;
    for (const editor::ResourceChoice& choice : choices)
    {
        result.push_back(choice.name);
    }
    return result;
}

// A project with Assets/Models/box.obj (whose .meta file already names its parts), Assets/Models/Props/lamp.obj and
// Assets/Textures/crate.png. Nothing is imported; the parts are registered by hand.
struct Fixture
{
    Fixture()
    {
        rm::registerBuiltinImporters(importers);
        const std::filesystem::path assetsFolder = project.path() / "Assets";
        writeFile(assetsFolder / "Models" / "box.obj", "v 0 0 0\n");
        writeFile(assetsFolder / "Models" / "Props" / "lamp.obj", "v 1 1 1\n");
        writeFile(assetsFolder / "Textures" / "crate.png", "not decoded by refresh");
        const rm::IAssetImporter* obj = importers.findByExtension(".obj");
        REQUIRE(obj != nullptr);
        rm::AssetMeta meta{.id = kBox, .importer = std::string(obj->id()), .importerVersion = obj->version()};
        meta.subAssets = {
            {"mesh/Lid", kLid}, {"mesh#1", kUnnamedMesh}, {"material/Wood", kWood}, {"texture/wood.png", kWoodTexture}};
        REQUIRE(rm::saveAssetMeta(rm::metaPathFor(assetsFolder / "Models" / "box.obj"), meta).has_value());
        const rm::IAssetImporter* png = importers.findByExtension(".png");
        REQUIRE(png != nullptr);
        REQUIRE(rm::saveAssetMeta(
                    rm::metaPathFor(assetsFolder / "Textures" / "crate.png"),
                    rm::AssetMeta{.id = kCrate, .importer = std::string(png->id()), .importerVersion = png->version()})
                    .has_value());
        assets.refresh(project.path(), importers);

        const rm::MeshData cube = rm::primitives::cube();
        REQUIRE(resources.addMesh(rm::builtin::kCubeMesh, rm::MeshHandle{.index = 0}, cube).has_value());
        REQUIRE(resources.addMesh(kLid, rm::MeshHandle{.index = 1}, cube).has_value());
        REQUIRE(resources.addMesh(kUnnamedMesh, rm::MeshHandle{.index = 2}, cube).has_value());
        REQUIRE(resources.addMaterial(kWood, rm::MaterialHandle{.index = 0}).has_value());
        REQUIRE(resources.addTexture(kCrate, rm::TextureHandle{.index = 0}).has_value());
    }

    rm::test::TemporaryDirectory project;
    rm::ImporterRegistry importers;
    rm::AssetDatabase assets;
    rm::ResourceRegistry resources;
};

} // namespace

TEST_CASE("Resource choices list registered built-ins first, then asset parts by name", "[editor][assets]")
{
    const Fixture fixture;
    REQUIRE(fixture.assets.assets().size() == 3);

    // Built-ins that are not registered (here every one but the cube) are left out.
    CHECK(names(editor::resourceChoices(editor::ResourceKind::Mesh, fixture.assets, fixture.resources)) ==
          std::vector<std::string>{"Cube (built-in)", "box.obj: Lid", "box.obj: shape #1"});
    CHECK(names(editor::resourceChoices(editor::ResourceKind::Material, fixture.assets, fixture.resources)) ==
          std::vector<std::string>{"box.obj: Wood"});
    // The model's texture part is not registered; the texture asset is, under its own GUID.
    CHECK(names(editor::resourceChoices(editor::ResourceKind::Texture, fixture.assets, fixture.resources)) ==
          std::vector<std::string>{"crate.png"});

    const rm::AssetRecord* box = fixture.assets.find(kBox);
    REQUIRE(box != nullptr);
    const std::vector<editor::ResourceChoice> parts =
        editor::assetParts(*box, editor::ResourceKind::Mesh, fixture.resources);
    REQUIRE(parts.size() == 2);
    CHECK(parts[0].id == kUnnamedMesh); // "mesh#1" sorts before "mesh/Lid"
    CHECK(parts[1].id == kLid);
}

TEST_CASE("Resource names say when a GUID is unset, unlisted or missing", "[editor][assets]")
{
    Fixture fixture;
    const std::vector<editor::ResourceChoice> choices =
        editor::resourceChoices(editor::ResourceKind::Mesh, fixture.assets, fixture.resources);
    CHECK(editor::resourceName(rm::Guid(), editor::ResourceKind::Mesh, choices, fixture.resources) == "None");
    CHECK(editor::resourceName(kLid, editor::ResourceKind::Mesh, choices, fixture.resources) == "box.obj: Lid");

    const rm::Guid stray(0x1234abcd00000000ULL, 1);
    REQUIRE(fixture.resources.addMesh(stray, rm::MeshHandle{.index = 3}, rm::primitives::cube()).has_value());
    const std::string unlisted = editor::resourceName(stray, editor::ResourceKind::Mesh, choices, fixture.resources);
    CHECK(unlisted.starts_with("Unlisted ("));
    // Registered as a mesh, but not as a material.
    CHECK(editor::resourceName(stray, editor::ResourceKind::Material, choices, fixture.resources)
              .starts_with("Missing ("));
}

TEST_CASE("Asset folders include every folder above an asset", "[editor][assets]")
{
    const Fixture fixture;
    CHECK(editor::assetFolders(fixture.assets) ==
          std::vector<std::string>{"Assets", "Assets/Models", "Assets/Models/Props", "Assets/Textures"});
    CHECK(editor::assetFolder("Assets/Models/box.obj") == "Assets/Models");
    CHECK(editor::assetFileName("Assets/Models/box.obj") == "box.obj");
    CHECK(editor::assetFolder("box.obj").empty());
    CHECK(editor::assetFileName("box.obj") == "box.obj");
}

TEST_CASE("Drag payload types differ per kind", "[editor][assets]")
{
    const std::string mesh = editor::payloadType(editor::ResourceKind::Mesh);
    const std::string material = editor::payloadType(editor::ResourceKind::Material);
    CHECK(mesh != material);
    CHECK(mesh != editor::kModelPayload);
    CHECK(material != editor::kModelPayload);
}
