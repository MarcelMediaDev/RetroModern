// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/UI/UiTextTests.cpp
//  Description: Unit tests for the built-in pixel font and for laying text out in a box.
// =====================================================================================================================

#include "Engine/UI/UiFont.h"
#include "Engine/UI/UiText.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace
{

using rm::UiTextAlign;

const rm::TextStyle kStyle{.face = &rm::pixelFont(), .atlas = {}, .scale = 1.0f};

std::vector<rm::UiQuad> layout(const std::string& text, UiTextAlign align = UiTextAlign::Left, float scale = 1.0f,
                               glm::vec2 box = {100.0f, 20.0f})
{
    rm::TextStyle style = kStyle;
    style.scale = scale;
    std::vector<rm::UiQuad> quads;
    rm::layoutText(text, style, align, {0.0f, 0.0f}, box, glm::vec4(1.0f), quads);
    return quads;
}

// The pixels of the atlas inside the glyph's cell (8 by 8), which hold ink.
struct Ink
{
    int inside = 0;  // in the glyph's own 5 columns
    int outside = 0; // in the rest of the cell
};

Ink inkOf(const rm::FontFace& face, char32_t character)
{
    const rm::FontGlyph* glyph = face.find(character);
    REQUIRE(glyph != nullptr);
    const auto width = static_cast<float>(face.atlas.width);
    const auto height = static_cast<float>(face.atlas.height);
    const auto left = static_cast<std::size_t>(glyph->uvTopLeft.x * width + 0.5f);
    const auto top = static_cast<std::size_t>((1.0f - glyph->uvTopLeft.y) * height + 0.5f);
    Ink ink;
    for (std::size_t row = 0; row < 8; ++row)
    {
        for (std::size_t column = 0; column < 8; ++column)
        {
            const std::size_t stored = face.atlas.height - 1 - (top + row);
            const std::size_t alpha = (stored * face.atlas.width + left + column) * 4 + 3;
            if (face.atlas.pixels[alpha] != 0)
            {
                ++(column < 5 ? ink.inside : ink.outside);
            }
        }
    }
    return ink;
}

} // namespace

TEST_CASE("The pixel font has ink for every printable character and none outside the glyphs", "[ui][font]")
{
    const rm::FontFace& face = rm::pixelFont();
    CHECK(face.atlas.pixels.size() == static_cast<std::size_t>(face.atlas.width) * face.atlas.height * 4);
    CHECK_FALSE(face.smooth);
    for (char32_t character = U'!'; character <= U'~'; ++character)
    {
        INFO("character " << static_cast<char>(character));
        const Ink ink = inkOf(face, character);
        CHECK(ink.inside > 0);
        CHECK(ink.outside == 0);
    }
    const rm::FontGlyph* space = face.find(U' ');
    REQUIRE(space != nullptr);
    CHECK(inkOf(face, U' ').inside == 0);
    CHECK(space->size == glm::vec2(0.0f));
    CHECK(space->advance == Catch::Approx(6.0f));
    CHECK(face.find(U'\u00e9') == nullptr);
}

TEST_CASE("Letters that differ do not share a picture", "[ui][font]")
{
    const rm::FontFace& face = rm::pixelFont();
    const rm::FontGlyph* o = face.find(U'O');
    const rm::FontGlyph* zero = face.find(U'0');
    REQUIRE((o != nullptr && zero != nullptr));
    CHECK(o->uvTopLeft != zero->uvTopLeft);
    CHECK(inkOf(face, U'I').inside < inkOf(face, U'W').inside);
}

TEST_CASE("Text is measured by its widest line and its line count", "[ui][text]")
{
    CHECK(rm::measureText("", kStyle) == glm::vec2(0.0f, 9.0f));
    CHECK(rm::measureText("Hello", kStyle) == glm::vec2(30.0f, 9.0f));
    CHECK(rm::measureText("Hi\nThere you", kStyle) == glm::vec2(54.0f, 18.0f));
    CHECK(rm::measureText("a\r\nb", kStyle) == glm::vec2(6.0f, 18.0f));
    rm::TextStyle big = kStyle;
    big.scale = 3.0f;
    CHECK(rm::measureText("Hello", big) == glm::vec2(90.0f, 27.0f));
}

TEST_CASE("Text is laid out one rectangle per visible character, on whole pixels", "[ui][text]")
{
    // A space is skipped but moves the pen.
    const std::vector<rm::UiQuad> quads = layout("A B");
    REQUIRE(quads.size() == 2);
    CHECK(quads[1].position.x - quads[0].position.x == Catch::Approx(12.0f));
    CHECK(quads[0].size == glm::vec2(5.0f, 8.0f));
    CHECK(quads[0].position == glm::vec2(0.0f, 6.0f)); // block of 9 centred in 20, rounded
    for (const rm::UiQuad& quad : layout("Hello", UiTextAlign::Center, 1.5f))
    {
        CHECK(quad.position.x == std::round(quad.position.x));
        CHECK(quad.position.y == std::round(quad.position.y));
    }
}

TEST_CASE("Text is aligned left, centre and right in its box", "[ui][text]")
{
    const std::vector<rm::UiQuad> left = layout("Hi", UiTextAlign::Left);
    const std::vector<rm::UiQuad> centre = layout("Hi", UiTextAlign::Center);
    const std::vector<rm::UiQuad> right = layout("Hi", UiTextAlign::Right);
    REQUIRE((left.size() == 2 && centre.size() == 2 && right.size() == 2));
    CHECK(left[0].position.x == 0.0f);
    CHECK(centre[0].position.x == 44.0f); // (100 - 12) / 2
    CHECK(right[0].position.x == 88.0f);
}

TEST_CASE("Lines start with a line break and are centred as a block", "[ui][text]")
{
    const std::vector<rm::UiQuad> quads = layout("A\nB", UiTextAlign::Left, 1.0f, {100.0f, 18.0f});
    REQUIRE(quads.size() == 2);
    CHECK(quads[0].position == glm::vec2(0.0f, 0.0f));
    CHECK(quads[1].position == glm::vec2(0.0f, 9.0f));
}

TEST_CASE("Characters the font lacks are drawn as a question mark", "[ui][text]")
{
    const rm::FontGlyph* question = rm::pixelFont().find(U'?');
    REQUIRE(question != nullptr);
    for (const std::string& text : {std::string("\xC3\xA9"), std::string("\xE2\x82\xAC"),
                                    std::string("\xF0\x9F\x98\x80"), std::string("\xFF"), std::string("\xC3")})
    {
        const std::vector<rm::UiQuad> quads = layout(text);
        REQUIRE(quads.size() == 1);
        CHECK(quads[0].uvTopLeft == question->uvTopLeft);
        CHECK(quads[0].uvBottomRight == question->uvBottomRight);
    }
    CHECK(layout("a\xC3\xA9z").size() == 3);
}

TEST_CASE("Text carries its colour and atlas", "[ui][text]")
{
    rm::TextStyle style = kStyle;
    style.atlas = rm::TextureHandle{.index = 3};
    std::vector<rm::UiQuad> quads;
    rm::layoutText("x", style, UiTextAlign::Left, {0.0f, 0.0f}, {20.0f, 20.0f}, glm::vec4(0.25f, 0.5f, 0.75f, 1.0f),
                   quads);
    REQUIRE(quads.size() == 1);
    CHECK(quads[0].color == glm::vec4(0.25f, 0.5f, 0.75f, 1.0f));
    CHECK(quads[0].texture == style.atlas);
    CHECK_FALSE(quads[0].smooth);
}