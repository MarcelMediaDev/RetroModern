// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/UI/UiText.cpp
//  Description: Implementation of text measuring and layout.
// =====================================================================================================================

#include "Engine/UI/UiText.h"

#include "Engine/Core/Assert.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace rm
{

namespace
{

constexpr char32_t kFallback = U'?';

// The next code point of `text` from `index`, which moves past it. A byte that is not valid UTF-8 gives '?'.
char32_t nextCharacter(std::string_view text, std::size_t& index)
{
    const auto byteAt = [text](std::size_t at) { return static_cast<unsigned char>(text[at]); };
    const unsigned char lead = byteAt(index);
    if (lead < 0x80)
    {
        ++index;
        return lead;
    }
    if (lead < 0xC0 || lead >= 0xF8)
    {
        ++index;
        return kFallback;
    }
    const std::size_t length = lead >= 0xF0 ? 4 : (lead >= 0xE0 ? 3 : 2);
    char32_t value = lead & (0xFFu >> (length + 1));
    if (index + length > text.size())
    {
        index = text.size();
        return kFallback;
    }
    for (std::size_t part = 1; part < length; ++part)
    {
        const unsigned char next = byteAt(index + part);
        if ((next & 0xC0u) != 0x80u)
        {
            ++index;
            return kFallback;
        }
        value = (value << 6) | (next & 0x3Fu);
    }
    index += length;
    return value;
}

const FontGlyph* glyphFor(const FontFace& face, char32_t character)
{
    const FontGlyph* glyph = face.find(character);
    return glyph != nullptr ? glyph : face.find(kFallback);
}

// One line's width in screen pixels.
float lineWidth(std::string_view line, const TextStyle& style)
{
    float width = 0.0f;
    std::size_t index = 0;
    while (index < line.size())
    {
        if (const FontGlyph* glyph = glyphFor(*style.face, nextCharacter(line, index)); glyph != nullptr)
        {
            width += glyph->advance * style.scale;
        }
    }
    return width;
}

// The text without its lines' ends: splits at '\n' and drops a '\r' before it.
std::vector<std::string_view> splitLines(std::string_view text)
{
    std::vector<std::string_view> lines;
    std::size_t start = 0;
    while (true)
    {
        const std::size_t end = text.find('\n', start);
        std::string_view line = text.substr(start, end == std::string_view::npos ? end : end - start);
        if (!line.empty() && line.back() == '\r')
        {
            line.remove_suffix(1);
        }
        lines.push_back(line);
        if (end == std::string_view::npos)
        {
            return lines;
        }
        start = end + 1;
    }
}

} // namespace

glm::vec2 measureText(std::string_view text, const TextStyle& style)
{
    RM_ASSERT(style.face != nullptr, "Text needs a font face");
    const std::vector<std::string_view> lines = splitLines(text);
    float widest = 0.0f;
    for (const std::string_view line : lines)
    {
        widest = std::max(widest, lineWidth(line, style));
    }
    return {widest, static_cast<float>(lines.size()) * style.face->lineHeight * style.scale};
}

void layoutText(std::string_view text, const TextStyle& style, UiTextAlign align, glm::vec2 boxPosition,
                glm::vec2 boxSize, const glm::vec4& color, std::vector<UiQuad>& out)
{
    RM_ASSERT(style.face != nullptr, "Text needs a font face");
    const std::vector<std::string_view> lines = splitLines(text);
    const float lineHeight = style.face->lineHeight * style.scale;
    float y = std::round(boxPosition.y + (boxSize.y - static_cast<float>(lines.size()) * lineHeight) * 0.5f);
    for (const std::string_view line : lines)
    {
        const float width = lineWidth(line, style);
        float x = boxPosition.x;
        switch (align)
        {
        case UiTextAlign::Left:
            break;
        case UiTextAlign::Center:
            x += (boxSize.x - width) * 0.5f;
            break;
        case UiTextAlign::Right:
            x += boxSize.x - width;
            break;
        }
        x = std::round(x);
        std::size_t index = 0;
        while (index < line.size())
        {
            const FontGlyph* glyph = glyphFor(*style.face, nextCharacter(line, index));
            if (glyph == nullptr)
            {
                continue;
            }
            if (glyph->size.x > 0.0f && glyph->size.y > 0.0f)
            {
                out.push_back(
                    UiQuad{.position = {std::round(x + glyph->offset.x * style.scale),
                                        std::round(y + glyph->offset.y * style.scale)},
                           .size = {std::round(glyph->size.x * style.scale), std::round(glyph->size.y * style.scale)},
                           .color = color,
                           .texture = style.atlas,
                           .uvTopLeft = glyph->uvTopLeft,
                           .uvBottomRight = glyph->uvBottomRight,
                           .smooth = style.face->smooth});
            }
            x += glyph->advance * style.scale;
        }
        y += lineHeight;
    }
}

} // namespace rm