// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Assets/FontBaker.cpp
//  Description: Implementation of the font checking and baking, which owns stb_truetype's implementation.
// =====================================================================================================================
#include "Engine/Assets/FontBaker.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

namespace rm
{

namespace
{

constexpr int kFirstAscii = 32;
constexpr int kLastAscii = 126;
constexpr int kFirstLatin1 = 160;
constexpr int kLastLatin1 = 255;
constexpr int kFirstAtlasSize = 128;
constexpr int kLastAtlasSize = 2048;
constexpr int kGlyphPadding = 1;

uint32_t bigEndian(std::span<const uint8_t> file, std::size_t at, std::size_t bytes)
{
    uint32_t value = 0;
    for (std::size_t index = 0; index < bytes; ++index)
    {
        value = (value << 8) | file[at + index];
    }
    return value;
}

// stb_truetype does not check what it reads, so the table directory, at least, is checked against the file's size
// first: every table must lie inside the file. Fonts are as trusted as any other file of the project; the glyph data
// inside the tables is not checked.
bool tablesFit(std::span<const uint8_t> file, std::size_t directory)
{
    constexpr std::size_t kHeaderBytes = 12;
    constexpr std::size_t kRecordBytes = 16;
    if (directory + kHeaderBytes > file.size())
    {
        return false;
    }
    const std::size_t count = bigEndian(file, directory + 4, 2);
    if (directory + kHeaderBytes + count * kRecordBytes > file.size())
    {
        return false;
    }
    for (std::size_t table = 0; table < count; ++table)
    {
        const std::size_t record = directory + kHeaderBytes + table * kRecordBytes;
        const uint64_t end = uint64_t{bigEndian(file, record + 8, 4)} + bigEndian(file, record + 12, 4);
        if (end > file.size())
        {
            return false;
        }
    }
    return true;
}

bool initFont(stbtt_fontinfo& info, std::span<const uint8_t> file)
{
    constexpr std::size_t kMinimumBytes = 16; // the most the first lookup reads, for font collections
    if (file.size() < kMinimumBytes)
    {
        return false;
    }
    const int offset = stbtt_GetFontOffsetForIndex(file.data(), 0);
    return offset >= 0 && tablesFit(file, static_cast<std::size_t>(offset)) &&
           stbtt_InitFont(&info, file.data(), offset) != 0;
}

std::vector<int> codepointsOf(const stbtt_fontinfo& info)
{
    std::vector<int> codepoints;
    for (int codepoint = kFirstAscii; codepoint <= kLastLatin1; ++codepoint)
    {
        if (codepoint > kLastAscii && codepoint < kFirstLatin1)
        {
            continue;
        }
        if (stbtt_FindGlyphIndex(&info, codepoint) != 0)
        {
            codepoints.push_back(codepoint);
        }
    }
    return codepoints;
}

} // namespace

Result<void> checkFont(std::span<const uint8_t> file, std::string_view name)
{
    stbtt_fontinfo info;
    if (!initFont(info, file))
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable TrueType or OpenType font", name);
    }
    if (codepointsOf(info).empty())
    {
        return makeError(ErrorCode::ParseError, "{}: the font has none of the characters from space to ~", name);
    }
    return {};
}

Result<FontFace> bakeFont(std::span<const uint8_t> file, float pixelHeight)
{
    stbtt_fontinfo info;
    if (!initFont(info, file))
    {
        return makeError(ErrorCode::ParseError, "not a readable TrueType or OpenType font");
    }
    std::vector<int> codepoints = codepointsOf(info);
    if (codepoints.empty() || pixelHeight < 1.0f)
    {
        return makeError(ErrorCode::InvalidArgument, "the font has no characters to draw at {} pixels", pixelHeight);
    }

    std::vector<stbtt_packedchar> packed(codepoints.size());
    int atlasSize = kFirstAtlasSize;
    std::vector<unsigned char> alpha;
    for (;; atlasSize *= 2)
    {
        if (atlasSize > kLastAtlasSize)
        {
            return makeError(ErrorCode::Unsupported, "the characters do not fit one {} x {} atlas at {} pixels",
                             kLastAtlasSize, kLastAtlasSize, pixelHeight);
        }
        alpha.assign(static_cast<std::size_t>(atlasSize) * static_cast<std::size_t>(atlasSize), 0);
        stbtt_pack_context context;
        if (stbtt_PackBegin(&context, alpha.data(), atlasSize, atlasSize, 0, kGlyphPadding, nullptr) == 0)
        {
            return makeError(ErrorCode::Internal, "the atlas could not be started");
        }
        stbtt_pack_range range{};
        range.font_size = pixelHeight;
        range.array_of_unicode_codepoints = codepoints.data();
        range.num_chars = static_cast<int>(codepoints.size());
        range.chardata_for_range = packed.data();
        const bool fits = stbtt_PackFontRanges(&context, file.data(), 0, &range, 1) != 0;
        stbtt_PackEnd(&context);
        if (fits)
        {
            break;
        }
    }

    const float scale = stbtt_ScaleForPixelHeight(&info, pixelHeight);
    int ascent = 0;
    int descent = 0;
    int lineGap = 0;
    stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
    const float ascentPixels = static_cast<float>(ascent) * scale;

    FontFace face;
    face.lineHeight = std::max(static_cast<float>(ascent - descent + lineGap) * scale, 1.0f);
    face.smooth = false;
    face.atlas.width = static_cast<uint32_t>(atlasSize);
    face.atlas.height = static_cast<uint32_t>(atlasSize);
    face.atlas.srgb = false;
    face.atlas.pixels.assign(alpha.size() * 4, 255);
    for (int row = 0; row < atlasSize; ++row)
    {
        // Rows of a texture are stored bottom to top.
        const std::size_t stored = static_cast<std::size_t>(atlasSize - 1 - row);
        for (int column = 0; column < atlasSize; ++column)
        {
            const std::size_t source =
                static_cast<std::size_t>(row) * static_cast<std::size_t>(atlasSize) + static_cast<std::size_t>(column);
            face.atlas
                .pixels[(stored * static_cast<std::size_t>(atlasSize) + static_cast<std::size_t>(column)) * 4 + 3] =
                alpha[source];
        }
    }
    const auto atlasPixels = static_cast<float>(atlasSize);
    for (std::size_t index = 0; index < codepoints.size(); ++index)
    {
        const stbtt_packedchar& character = packed[index];
        face.glyphs[static_cast<char32_t>(codepoints[index])] = FontGlyph{
            .advance = character.xadvance,
            .offset = {character.xoff, character.yoff + ascentPixels},
            .size = {static_cast<float>(character.x1 - character.x0), static_cast<float>(character.y1 - character.y0)},
            .uvTopLeft = {static_cast<float>(character.x0) / atlasPixels,
                          1.0f - static_cast<float>(character.y0) / atlasPixels},
            .uvBottomRight = {static_cast<float>(character.x1) / atlasPixels,
                              1.0f - static_cast<float>(character.y1) / atlasPixels},
        };
    }
    return face;
}

} // namespace rm