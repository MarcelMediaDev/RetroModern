// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Assets/FontTests.cpp
//  Description: Unit tests for checking font files, importing them and drawing their characters onto an atlas.
// =====================================================================================================================

#include "Engine/Assets/FontBaker.h"
#include "Engine/Assets/FontImporter.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Tests/TestFonts.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

namespace
{

void writeBytes(const std::filesystem::path& file, const std::vector<uint8_t>& bytes)
{
    std::filesystem::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

// How many atlas pixels inside the glyph's rectangle have ink.
std::size_t inkIn(const rm::FontFace& face, const rm::FontGlyph& glyph)
{
    const auto width = static_cast<float>(face.atlas.width);
    const auto height = static_cast<float>(face.atlas.height);
    const auto left = static_cast<std::size_t>(glyph.uvTopLeft.x * width + 0.5f);
    const auto top = static_cast<std::size_t>((1.0f - glyph.uvTopLeft.y) * height + 0.5f);
    std::size_t ink = 0;
    for (std::size_t row = 0; row < static_cast<std::size_t>(glyph.size.y + 0.5f); ++row)
    {
        for (std::size_t column = 0; column < static_cast<std::size_t>(glyph.size.x + 0.5f); ++column)
        {
            const std::size_t stored = face.atlas.height - 1 - (top + row);
            ink += face.atlas.pixels[(stored * face.atlas.width + left + column) * 4 + 3] > 127 ? 1 : 0;
        }
    }
    return ink;
}

} // namespace

TEST_CASE("A font file is checked", "[assets][font]")
{
    const std::vector<uint8_t> font = rm::test::makeSquareFont();
    CHECK(rm::checkFont(font, "square.ttf").has_value());

    const rm::Result<void> empty = rm::checkFont({}, "empty.ttf");
    REQUIRE_FALSE(empty);
    CHECK(empty.error().message == "empty.ttf: not a readable TrueType or OpenType font");

    const std::string text = "These are not the glyphs you are looking for";
    const std::vector<uint8_t> notFont(text.begin(), text.end());
    CHECK_FALSE(rm::checkFont(notFont, "text.ttf"));
    CHECK_FALSE(rm::checkFont(std::span(font).first(20), "cut.ttf"));
}

TEST_CASE("The font importer reads the file and keeps its bytes", "[assets][font]")
{
    const rm::test::TemporaryDirectory directory;
    const std::vector<uint8_t> font = rm::test::makeSquareFont();
    writeBytes(directory.path() / "square.TTF", font);
    writeBytes(directory.path() / "broken.otf", {1, 2, 3, 4});
    const rm::FontImporter importer;
    const rm::AssetMeta meta{.id = rm::Guid::generate(), .importer = "font", .importerVersion = 1};

    const rm::Result<rm::ImportedAsset> imported = importer.import(directory.path() / "square.TTF", meta);
    REQUIRE(imported);
    REQUIRE(imported->font != nullptr);
    CHECK(*imported->font == font);
    CHECK(imported->textures.empty());
    CHECK(imported->meshes.empty());
    CHECK_FALSE(imported->audio.has_value());

    CHECK_FALSE(importer.import(directory.path() / "broken.otf", meta));
    CHECK_FALSE(importer.import(directory.path() / "missing.ttf", meta));
    CHECK(importer.type() == rm::AssetType::Font);
    CHECK(rm::toString(rm::AssetType::Font) == "Font");
}

TEST_CASE("Font files are found by their extension", "[assets][font]")
{
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    for (const char* extension : {".ttf", ".TTF", ".otf"})
    {
        const rm::IAssetImporter* importer = importers.findByExtension(extension);
        REQUIRE(importer != nullptr);
        CHECK(importer->id() == "font");
    }
}

TEST_CASE("Baking a font draws its characters at the asked size", "[assets][font]")
{
    const std::vector<uint8_t> file = rm::test::makeSquareFont();
    const rm::Result<rm::FontFace> baked = rm::bakeFont(file, 20.0f);
    REQUIRE(baked);
    const rm::FontFace& face = *baked;

    // 1000 units to the em at 20 pixels: 0.02 pixels to the unit.
    CHECK(face.lineHeight == Catch::Approx(20.0f));
    CHECK_FALSE(face.smooth);
    CHECK(face.glyphs.size() == 3);
    CHECK(face.find(U'C') == nullptr);
    CHECK(face.find(U'\u00e9') == nullptr);

    const rm::FontGlyph* space = face.find(U' ');
    REQUIRE(space != nullptr);
    CHECK(space->advance == Catch::Approx(10.0f));
    CHECK(space->size == glm::vec2(0.0f));

    const rm::FontGlyph* square = face.find(U'A');
    REQUIRE(square != nullptr);
    CHECK(square->advance == Catch::Approx(14.0f));
    CHECK(square->size.x == Catch::Approx(10.0f).margin(1.5));
    CHECK(square->size.y == Catch::Approx(14.0f).margin(1.5));
    CHECK(square->offset.x == Catch::Approx(2.0f).margin(1.5)); // 100 units from the pen
    CHECK(square->offset.y == Catch::Approx(2.0f).margin(1.5)); // 16 pixels of ascent, 14 of height
    // Solid inside: nearly every pixel of the rectangle has ink.
    CHECK(inkIn(face, *square) >= static_cast<std::size_t>(square->size.x * square->size.y * 0.9f));

    const rm::FontGlyph* triangle = face.find(U'B');
    REQUIRE(triangle != nullptr);
    const float rectangle = triangle->size.x * triangle->size.y;
    CHECK(static_cast<float>(inkIn(face, *triangle)) < rectangle * 0.7f);
    CHECK(static_cast<float>(inkIn(face, *triangle)) > rectangle * 0.3f);
}

TEST_CASE("The atlas grows with the size, in whole pixels of one atlas pixel per screen pixel", "[assets][font]")
{
    const std::vector<uint8_t> file = rm::test::makeSquareFont();
    const rm::Result<rm::FontFace> small = rm::bakeFont(file, 8.0f);
    const rm::Result<rm::FontFace> large = rm::bakeFont(file, 200.0f);
    REQUIRE((small && large));
    CHECK(small->atlas.width == 128);
    CHECK(large->atlas.width > small->atlas.width);
    CHECK(large->atlas.width == large->atlas.height);
    CHECK(large->atlas.pixels.size() == static_cast<std::size_t>(large->atlas.width) * large->atlas.height * 4);
    CHECK_FALSE(large->atlas.srgb);
    CHECK(large->lineHeight == Catch::Approx(200.0f));
    // Every pixel is white; only the alpha holds the shape.
    for (std::size_t index = 0; index < small->atlas.pixels.size(); index += 4)
    {
        REQUIRE(small->atlas.pixels[index] == 255);
        REQUIRE(small->atlas.pixels[index + 2] == 255);
    }
}

TEST_CASE("Baking fails for what cannot be drawn", "[assets][font]")
{
    const std::vector<uint8_t> file = rm::test::makeSquareFont();
    CHECK_FALSE(rm::bakeFont({}, 16.0f));
    CHECK_FALSE(rm::bakeFont(file, 0.0f));
    const rm::Result<rm::FontFace> huge = rm::bakeFont(file, 6000.0f);
    REQUIRE_FALSE(huge);
    CHECK(huge.error().code == rm::ErrorCode::Unsupported);
}