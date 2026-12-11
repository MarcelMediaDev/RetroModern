// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/TestFonts.h
//  Description: Makes a tiny TrueType font in memory for tests, so they do not depend on font files.
// =====================================================================================================================

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rm::test
{

// A font of 1000 units to the em with an ascent of 800 and a descent of 200, so a line is as tall as the em. It has
// three characters: a space (advance 500), 'A', a square 500 wide and 700 tall that starts 100 from the pen and rests
// on the baseline, and 'B', a triangle of the same size; both advance 700.
inline std::vector<uint8_t> makeSquareFont()
{
    using Bytes = std::vector<uint8_t>;
    const auto put16 = [](Bytes& bytes, int value)
    {
        bytes.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
        bytes.push_back(static_cast<uint8_t>(value & 0xFF));
    };
    const auto put32 = [&put16](Bytes& bytes, uint32_t value)
    {
        put16(bytes, static_cast<int>(value >> 16));
        put16(bytes, static_cast<int>(value & 0xFFFFU));
    };
    const auto pad = [](Bytes& bytes)
    {
        while (bytes.size() % 4 != 0)
        {
            bytes.push_back(0);
        }
    };

    // A glyph of straight lines through `points`, each given as x then y.
    const auto glyph = [&put16, &pad](const std::vector<std::array<int, 2>>& points)
    {
        Bytes data;
        put16(data, 1); // one contour
        put16(data, 100);
        put16(data, 0);
        put16(data, 600);
        put16(data, 700);
        put16(data, static_cast<int>(points.size()) - 1);
        put16(data, 0); // no instructions
        for (std::size_t index = 0; index < points.size(); ++index)
        {
            data.push_back(1); // on the curve, coordinates as 16-bit changes
        }
        int previous = 0;
        for (const auto& point : points)
        {
            put16(data, point[0] - previous);
            previous = point[0];
        }
        previous = 0;
        for (const auto& point : points)
        {
            put16(data, point[1] - previous);
            previous = point[1];
        }
        pad(data);
        return data;
    };

    Bytes glyf;
    std::vector<uint32_t> starts{0, 0, 0}; // .notdef and the space have no outline
    const Bytes square = glyph({{100, 0}, {600, 0}, {600, 700}, {100, 700}});
    glyf.insert(glyf.end(), square.begin(), square.end());
    starts.push_back(static_cast<uint32_t>(glyf.size()));
    const Bytes triangle = glyph({{100, 0}, {600, 0}, {350, 700}});
    glyf.insert(glyf.end(), triangle.begin(), triangle.end());
    starts.push_back(static_cast<uint32_t>(glyf.size()));

    Bytes loca;
    for (const uint32_t start : starts)
    {
        put16(loca, static_cast<int>(start / 2));
    }

    Bytes head;
    put32(head, 0x00010000);
    put32(head, 0x00010000);
    put32(head, 0);
    put32(head, 0x5F0F3CF5);
    put16(head, 0);
    put16(head, 1000); // units per em
    for (int index = 0; index < 4; ++index)
    {
        put32(head, 0); // created and modified
    }
    put16(head, 0);
    put16(head, 0);
    put16(head, 600);
    put16(head, 700);
    put16(head, 0);
    put16(head, 8);
    put16(head, 2);
    put16(head, 0); // short offsets in loca
    put16(head, 0);

    Bytes maxp;
    put32(maxp, 0x00005000);
    put16(maxp, 4); // glyphs

    Bytes hhea;
    put32(hhea, 0x00010000);
    put16(hhea, 800);
    put16(hhea, -200);
    put16(hhea, 0);
    put16(hhea, 700);
    for (int index = 0; index < 11; ++index)
    {
        put16(hhea, 0);
    }
    put16(hhea, 4); // metrics

    Bytes hmtx;
    for (const int advance : {500, 500, 700, 700})
    {
        put16(hmtx, advance);
        put16(hmtx, 0);
    }

    // Format 4: the space, then 'A' to 'B', then the required last segment.
    Bytes cmap;
    put16(cmap, 0);
    put16(cmap, 1);
    put16(cmap, 3);
    put16(cmap, 1);
    put32(cmap, 12);
    put16(cmap, 4);
    put16(cmap, 16 + 3 * 8);
    put16(cmap, 0);
    put16(cmap, 6);
    put16(cmap, 4);
    put16(cmap, 1);
    put16(cmap, 2);
    for (const int end : {32, 66, 0xFFFF})
    {
        put16(cmap, end);
    }
    put16(cmap, 0);
    for (const int start : {32, 65, 0xFFFF})
    {
        put16(cmap, start);
    }
    for (const int delta : {1 - 32, 2 - 65, 1})
    {
        put16(cmap, delta & 0xFFFF);
    }
    for (int index = 0; index < 3; ++index)
    {
        put16(cmap, 0);
    }

    struct Table
    {
        const char* tag;
        Bytes data;
    };
    std::vector<Table> tables{{"cmap", cmap}, {"glyf", glyf}, {"head", head}, {"hhea", hhea},
                              {"hmtx", hmtx}, {"loca", loca}, {"maxp", maxp}};
    Bytes font;
    put32(font, 0x00010000);
    put16(font, static_cast<int>(tables.size()));
    put16(font, 64);
    put16(font, 2);
    put16(font, 48);
    std::size_t offset = 12 + 16 * tables.size();
    for (Table& table : tables)
    {
        pad(table.data);
        for (const char* tag = table.tag; *tag != 0; ++tag)
        {
            font.push_back(static_cast<uint8_t>(*tag));
        }
        put32(font, 0);
        put32(font, static_cast<uint32_t>(offset));
        put32(font, static_cast<uint32_t>(table.data.size()));
        offset += table.data.size();
    }
    for (const Table& table : tables)
    {
        font.insert(font.end(), table.data.begin(), table.data.end());
    }
    return font;
}

} // namespace rm::test