// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Serialization/GeometrySerializerTests.cpp
//  Description: Tests of base64 and of rm.geometry files: the version 1 fixture, exact round trips, refusal of
//               damaged files and the geometry importer.
// =====================================================================================================================

#include "Engine/Assets/GeometryImporter.h"
#include "Engine/Core/Base64.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Serialization/GeometrySerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace
{

std::filesystem::path fixture()
{
    return std::filesystem::path(RM_TEST_DATA_DIR) / "Serialization" / "rm.geometry" / "v1.json";
}

rm::geometry::PolyMesh box()
{
    return rm::geometry::generateShape(rm::geometry::ShapeParams{.kind = rm::geometry::ShapeKind::Box,
                                                                 .size = {2.0f, 1.0f, 3.0f}});
}

std::string replaced(std::string text, const std::string& from, const std::string& to)
{
    const std::size_t at = text.find(from);
    REQUIRE(at != std::string::npos);
    text.replace(at, from.size(), to);
    return text;
}

} // namespace

TEST_CASE("Base64 matches the RFC 4648 examples and round trips", "[serialization][geometry]")
{
    const auto bytes = [](std::string_view text) { return std::vector<uint8_t>(text.begin(), text.end()); };
    CHECK(rm::base64Encode(bytes("")) == "");
    CHECK(rm::base64Encode(bytes("f")) == "Zg==");
    CHECK(rm::base64Encode(bytes("fo")) == "Zm8=");
    CHECK(rm::base64Encode(bytes("foo")) == "Zm9v");
    CHECK(rm::base64Encode(bytes("foobar")) == "Zm9vYmFy");
    for (const std::string_view text : {"", "f", "fo", "foo", "foob", "fooba", "foobar"})
    {
        const rm::Result<std::vector<uint8_t>> decoded = rm::base64Decode(rm::base64Encode(bytes(text)));
        REQUIRE(decoded);
        CHECK(*decoded == bytes(text));
    }
    std::vector<uint8_t> all(256);
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        all[i] = static_cast<uint8_t>(i);
    }
    const rm::Result<std::vector<uint8_t>> decoded = rm::base64Decode(rm::base64Encode(all));
    REQUIRE(decoded);
    CHECK(*decoded == all);
}

TEST_CASE("Base64 refuses text that is not base64", "[serialization][geometry]")
{
    CHECK_FALSE(rm::base64Decode("Zg="));      // length
    CHECK_FALSE(rm::base64Decode("Zg=a"));     // data after padding
    CHECK_FALSE(rm::base64Decode("Z==="));     // too much padding
    CHECK_FALSE(rm::base64Decode("Zm9!"));     // outside the alphabet
    CHECK_FALSE(rm::base64Decode("=Zm9"));     // padding at the start
    CHECK_FALSE(rm::base64Decode("Zg==Zm9v")); // padding in the middle
}

TEST_CASE("Version 1 geometry files load and save back identically", "[serialization][geometry]")
{
    rm::Result<std::string> text = rm::readTextFile(fixture());
    REQUIRE(text);
    // A checkout may have turned the fixture's line endings into CRLF.
    std::erase(*text, '\r');
    const rm::Result<rm::geometry::PolyMesh> mesh = rm::deserializeGeometry(*text, "v1.json");
    REQUIRE(mesh);
    REQUIRE(mesh->positions.size() == 3);
    CHECK(mesh->positions[1] == glm::vec3(1.0f, 0.0f, 0.0f));
    CHECK(mesh->positions[2] == glm::vec3(0.0f, 1.0f, 0.0f));
    REQUIRE(mesh->faces.size() == 1);
    CHECK(mesh->faces[0].first == 0);
    CHECK(mesh->faces[0].count == 3);
    CHECK(mesh->faces[0].slot == 1);
    CHECK(mesh->smoothAngleDegrees == 30.0f);
    CHECK(rm::serializeGeometry(*mesh) == *text);
}

TEST_CASE("Meshes round trip exactly and always give the same text", "[serialization][geometry]")
{
    for (const rm::geometry::ShapeInfo& info : rm::geometry::shapeKinds())
    {
        const rm::geometry::PolyMesh mesh =
            rm::geometry::generateShape(rm::geometry::ShapeParams{.kind = info.kind, .size = {1.5f, 2.25f, 0.75f}});
        const std::string text = rm::serializeGeometry(mesh);
        CHECK(rm::serializeGeometry(mesh) == text);
        const rm::Result<rm::geometry::PolyMesh> loaded = rm::deserializeGeometry(text, info.name);
        REQUIRE(loaded);
        CHECK(*loaded == mesh);
    }
}

TEST_CASE("Damaged geometry files are refused with the problem", "[serialization][geometry]")
{
    const std::string good = rm::serializeGeometry(box());
    CHECK_FALSE(rm::deserializeGeometry("", "empty"));
    CHECK_FALSE(rm::deserializeGeometry("{", "broken"));
    CHECK_FALSE(rm::deserializeGeometry(replaced(good, "rm.geometry", "rm.scene"), "wrong"));

    const rm::Result<rm::geometry::PolyMesh> newer =
        rm::deserializeGeometry(replaced(good, "\"version\": 1", "\"version\": 2"), "newer.rmgeo");
    REQUIRE_FALSE(newer);
    CHECK(newer.error().code == rm::ErrorCode::Unsupported);

    // The vertex data is cut short, so its length no longer matches its count.
    const std::size_t dataAt = good.find("\"data\": \"") + 9;
    std::string cut = good;
    cut.erase(dataAt, 8);
    const rm::Result<rm::geometry::PolyMesh> cutResult = rm::deserializeGeometry(cut, "cut.rmgeo");
    REQUIRE_FALSE(cutResult);
    CHECK(cutResult.error().code == rm::ErrorCode::ParseError);
    CHECK(cutResult.error().message.starts_with("cut.rmgeo: /data/positions/"));

    // A corner that names a vertex the mesh does not have: validate refuses it, with the file's name.
    rm::geometry::PolyMesh bad = box();
    bad.corners[0] = static_cast<uint32_t>(bad.positions.size() + 5);
    const rm::Result<rm::geometry::PolyMesh> badResult =
        rm::deserializeGeometry(rm::serializeGeometry(bad), "bad.rmgeo");
    REQUIRE_FALSE(badResult);
    CHECK(badResult.error().message.starts_with("bad.rmgeo: /data: "));

    // A damaged count must not allocate gigabytes.
    const std::size_t countAt = good.find("\"count\": ");
    REQUIRE(countAt != std::string::npos);
    std::string huge = good;
    huge.replace(countAt, good.find(',', countAt) - countAt, "\"count\": 4000000000");
    CHECK_FALSE(rm::deserializeGeometry(huge, "huge.rmgeo"));
}

TEST_CASE("The geometry importer reads .rmgeo files and refuses anything else", "[assets][geometry]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path path = directory.path() / "crate.rmgeo";
    REQUIRE(rm::saveGeometry(path, box()));
    REQUIRE(rm::writeTextFileAtomically(directory.path() / "broken.rmgeo", "not geometry"));

    const rm::GeometryImporter importer;
    CHECK(importer.id() == "geometry");
    CHECK(importer.type() == rm::AssetType::Geometry);
    const rm::AssetMeta meta{.id = rm::Guid::generate(), .importer = "geometry", .importerVersion = 1};
    const rm::Result<rm::ImportedAsset> imported = importer.import(path, meta);
    REQUIRE(imported);
    REQUIRE(imported->geometry);
    CHECK(*imported->geometry == box());
    CHECK(imported->meshes.empty());
    CHECK_FALSE(importer.import(directory.path() / "broken.rmgeo", meta));
    CHECK_FALSE(importer.import(directory.path() / "missing.rmgeo", meta));
}
