// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Serialization/MaterialSerializerTests.cpp
//  Description: Tests of rm.material files: the version 2 fixture, version 1 image paths turned into GUIDs, refusal
//               of damaged files, and the material importer.
// =====================================================================================================================

#include "Engine/Assets/MaterialImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/MaterialSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>

namespace
{

std::filesystem::path fixture(const char* version)
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / "rm.material" / version;
}

std::string fixtureText(const char* version)
{
    rm::Result<std::string> text = rm::readTextFile(fixture(version));
    REQUIRE(text);
    // A checkout may have turned the fixture's line endings into CRLF.
    std::erase(*text, '\r');
    return *text;
}

const rm::Guid kBrick = rm::Guid::parse("0f1e2d3c4b5a69788796a5b4c3d2e1f0").value();

} // namespace

TEST_CASE("Version 2 material files load and save back identically", "[serialization][material]")
{
    const std::string text = fixtureText("v2.json");
    const rm::Result<rm::MaterialFile> material = rm::deserializeMaterial(text, "v2.json");
    REQUIRE(material);
    CHECK(material->baseColor == glm::vec3(1.0f, 0.5f, 0.25f));
    CHECK(material->texture == kBrick);
    CHECK(material->doubleSided);
    CHECK(rm::serializeMaterial(*material) == text);
}

TEST_CASE("Version 1 material files find their image's GUID through its .meta file", "[serialization][material]")
{
    const rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path materials = project.path() / "Materials";
    std::filesystem::create_directories(materials);
    std::filesystem::create_directories(project.path() / "Textures");
    std::filesystem::copy_file(fixture("v1.json"), materials / "Brick.rmmat");

    // Without the image's .meta file the material keeps its other settings and shows no image.
    rm::Result<rm::MaterialFile> unknown = rm::loadMaterial(materials / "Brick.rmmat");
    REQUIRE(unknown);
    CHECK_FALSE(unknown->texture.isValid());
    CHECK(unknown->doubleSided);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);

    REQUIRE(rm::saveAssetMeta(rm::metaPathFor(project.path() / "Textures" / "brick.png"),
                              rm::AssetMeta{.id = kBrick, .importer = "texture", .importerVersion = 1}));
    const rm::Result<rm::MaterialFile> upgraded = rm::loadMaterial(materials / "Brick.rmmat");
    REQUIRE(upgraded);
    CHECK(upgraded->texture == kBrick);
    CHECK(rm::serializeMaterial(*upgraded) == fixtureText("v2.json"));

    // The importer leaves the image to the asset database, which looks it up by GUID.
    const rm::Result<rm::ImportedAsset> imported =
        rm::MaterialImporter().import(materials / "Brick.rmmat", rm::AssetMeta{});
    REQUIRE(imported);
    REQUIRE(imported->materials.size() == 1);
    CHECK(imported->textures.empty());
    CHECK(imported->materials[0].textureAsset == kBrick);
    CHECK(imported->materials[0].cullMode == rm::CullMode::None);
    CHECK(imported->materials[0].surfaceShader.empty());
    rm::AssetMeta effects;
    effects.settings["water"] = true;
    const auto water = rm::MaterialImporter().import(materials / "Brick.rmmat", effects);
    REQUIRE(water);
    CHECK(water->materials.at(0).surfaceShader == "Lit/Water");
    effects.settings["wind"] = true;
    CHECK_FALSE(rm::MaterialImporter().import(materials / "Brick.rmmat", effects));
}

TEST_CASE("Material effects select one surface shader and preserve the texture GUID", "[serialization][material]")
{
    const rm::MaterialImporter importer;
    rm::AssetMeta defaults;
    for (const auto& option : importer.settings())
    {
        defaults.settings.emplace(option.name, option.defaultValue);
    }
    const auto standard = importer.import(fixture("v2.json"), defaults);
    REQUIRE(standard);
    CHECK(standard->materials.at(0).surfaceShader.empty());

    struct Selection
    {
        const char* name;
        const char* shader;
    };
    constexpr Selection kSelections[] = {
        {"water", "Lit/Water"},
        {"display", "Lit/Display"},
        {"wind", "Lit/Wind"},
        {"relief", "Lit/Relief"},
        {"glazing", "Lit/Glazing"},
        {"window", "Lit/Window"},
        {"particle", "Lit/Particle"},
    };
    for (const auto& selection : kSelections)
    {
        CAPTURE(selection.name);
        REQUIRE(defaults.settings.contains(selection.name));
        CHECK(defaults.settings.at(selection.name) == rm::ImportSettingValue{false});
        rm::AssetMeta meta = defaults;
        meta.settings[selection.name] = true;
        const auto imported = importer.import(fixture("v2.json"), meta);
        REQUIRE(imported);
        CHECK(imported->textures.empty());
        CHECK(imported->materials.at(0).textureAsset == kBrick);
        CHECK(imported->materials.at(0).surfaceShader == selection.shader);
    }

    defaults.settings["glazing"] = true;
    defaults.settings["relief"] = true;
    const auto conflict = importer.import(fixture("v2.json"), defaults);
    REQUIRE_FALSE(conflict);
    CHECK(conflict.error().code == rm::ErrorCode::ParseError);
}

TEST_CASE("Damaged material files are refused with the problem", "[serialization][material]")
{
    const std::string text = fixtureText("v2.json");
    const auto refused = [](const std::string& damaged) { return !rm::deserializeMaterial(damaged, "m").has_value(); };
    std::string badGuid = text;
    badGuid.replace(badGuid.find("0f1e2d3c"), 8, "nothex!!");
    CHECK(refused(badGuid));
    std::string badColour = text;
    badColour.replace(badColour.find("0.25"), 4, "2.50");
    CHECK(refused(badColour));
    std::string newer = text;
    newer.replace(newer.find("\"version\": 2"), 12, "\"version\": 9");
    CHECK(refused(newer));
}
