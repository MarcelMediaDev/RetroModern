// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Serialization/AssetMetaSerializerTests.cpp
//  Description: Tests of rm.meta files: the version 1 fixture, deterministic output, validation of GUIDs, importers
//               and settings, unknown fields and newer versions.
// =====================================================================================================================

#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <format>
#include <string>
#include <variant>

namespace
{

std::filesystem::path fixture()
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / "rm.meta" / "v1.json";
}

std::string metaText(std::string_view fields, uint32_t version = 1)
{
    return std::format(R"({{"format": "rm.meta", "version": {}, "data": {{{}}}}})", version, fields);
}

} // namespace

TEST_CASE("Version 1 meta files load and save back identically", "[serialization][meta]")
{
    rm::Result<std::string> text = rm::readTextFile(fixture());
    REQUIRE(text);
    // A checkout may have turned the fixture's line endings into CRLF.
    std::erase(*text, '\r');
    const rm::Result<rm::AssetMeta> meta = rm::deserializeAssetMeta(*text, "v1.json");
    REQUIRE(meta);
    CHECK(meta->id.toString() == "0f1e2d3c4b5a69788796a5b4c3d2e1f0");
    CHECK(meta->importer == "texture");
    CHECK(meta->importerVersion == 1);
    REQUIRE(meta->settings.size() == 2);
    CHECK(std::get<bool>(meta->settings.at("srgb")) == false);
    CHECK(std::get<double>(meta->settings.at("scale")) == 0.25);
    REQUIRE(meta->subAssets.size() == 1);
    CHECK(meta->subAssets.at("mesh/0").toString() == "00112233445566778899aabbccddeeff");
    CHECK(rm::serializeAssetMeta(*meta) == *text);
}

TEST_CASE("Meta files are saved beside their source and loaded back", "[serialization][meta]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path source = directory.path() / "crate.png";
    CHECK(rm::metaPathFor(source) == directory.path() / "crate.png.meta");

    const rm::AssetMeta meta{
        .id = rm::Guid::generate(), .importer = "texture", .importerVersion = 3, .settings = {{"srgb", true}}};
    REQUIRE(rm::saveAssetMeta(rm::metaPathFor(source), meta));
    const rm::Result<rm::AssetMeta> loaded = rm::loadAssetMeta(rm::metaPathFor(source));
    REQUIRE(loaded);
    CHECK(loaded->id == meta.id);
    CHECK(loaded->importerVersion == 3);
    CHECK(loaded->settings == meta.settings);
    CHECK(loaded->subAssets.empty());
    CHECK_FALSE(rm::loadAssetMeta(directory.path() / "missing.png.meta"));
}

TEST_CASE("Meta files without a valid GUID or importer are refused", "[serialization][meta]")
{
    const std::string_view valid = R"("id": "0f1e2d3c4b5a69788796a5b4c3d2e1f0", "importer": "texture", )";
    CHECK(rm::deserializeAssetMeta(metaText(std::string(valid) + R"("importerVersion": 1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(metaText(R"("importer": "texture", "importerVersion": 1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(
        metaText(R"("id": "00000000000000000000000000000000", "importer": "texture", "importerVersion": 1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(metaText(R"("id": "xyz", "importer": "texture", "importerVersion": 1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(
        metaText(R"("id": "0f1e2d3c4b5a69788796a5b4c3d2e1f0", "importer": "", "importerVersion": 1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(metaText(std::string(valid) + R"("importerVersion": -1)"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(
        metaText(std::string(valid) + R"("importerVersion": 1, "settings": {"name": "text"})"), "a"));
    CHECK_FALSE(rm::deserializeAssetMeta(
        metaText(std::string(valid) + R"("importerVersion": 1, "subAssets": {"mesh/0": "nope"})"), "a"));

    const auto error = rm::deserializeAssetMeta(metaText(R"("importer": "texture", "importerVersion": 1)"), "a.meta");
    REQUIRE_FALSE(error);
    CHECK(error.error().code == rm::ErrorCode::ParseError);
    CHECK(error.error().message == "a.meta: /data/id: is missing");
}

TEST_CASE("Unknown meta fields are ignored with a warning, newer versions are refused", "[serialization][meta]")
{
    rm::test::LogCapture capture;
    const auto meta = rm::deserializeAssetMeta(
        metaText(R"("id": "0f1e2d3c4b5a69788796a5b4c3d2e1f0", "importer": "texture", "importerVersion": 1, "x": 1)"),
        "a");
    REQUIRE(meta);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);

    const auto newer = rm::deserializeAssetMeta(
        metaText(R"("id": "0f1e2d3c4b5a69788796a5b4c3d2e1f0", "importer": "texture", "importerVersion": 1)", 2), "a");
    REQUIRE_FALSE(newer);
    CHECK(newer.error().code == rm::ErrorCode::Unsupported);
}
