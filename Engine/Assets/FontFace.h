// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Assets/FontFace.h
//  Description: A font at one size as the interface draws it: glyph sizes and where each lies on one atlas picture.
// =====================================================================================================================
#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec2.hpp>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace rm
{

// The bytes of a font file, shared by whoever draws with it.
using FontData = std::shared_ptr<const std::vector<uint8_t>>;

// One character of a font. Measurements are in pixels of the face (see FontFace).
struct FontGlyph
{
    float advance = 0.0f;      // how far the pen moves right after it
    glm::vec2 offset{0.0f};    // from the pen, at the top of the line, to the glyph's top-left corner
    glm::vec2 size{0.0f};      // of the drawn part; zero for characters with nothing to draw, such as a space
    glm::vec2 uvTopLeft{0.0f}; // on the atlas (see UiQuad)
    glm::vec2 uvBottomRight{0.0f};
};

struct FontFace
{
    float lineHeight = 0.0f; // from one line to the next
    bool smooth = false;     // the atlas is sampled with blending between pixels
    // The atlas: white with the glyph shapes in the alpha channel, to be uploaded as a texture.
    TextureData atlas;
    std::unordered_map<char32_t, FontGlyph> glyphs;

    // Null when the font has no such character.
    [[nodiscard]] const FontGlyph* find(char32_t character) const
    {
        const auto found = glyphs.find(character);
        return found != glyphs.end() ? &found->second : nullptr;
    }
};

} // namespace rm