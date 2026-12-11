// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/UI/UiText.h
//  Description: Measures text and turns it into interface rectangles, one per character.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/UI/UiFont.h"

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <string_view>
#include <vector>

namespace rm
{

// A font face with the picture its atlas was uploaded as and how many screen pixels one pixel of the face is.
struct TextStyle
{
    const FontFace* face = nullptr;
    TextureHandle atlas; // invalid before the atlas is uploaded: the rectangles then have no texture
    float scale = 1.0f;
};

// The size in screen pixels of the text, which is UTF-8: its widest line, and its lines one `lineHeight` apart.
// Characters the font does not have count as '?'; a '\n' starts a new line.
[[nodiscard]] glm::vec2 measureText(std::string_view text, const TextStyle& style);

// Appends the rectangles that draw `text` with its block centred vertically in the box and every line aligned
// horizontally in it. Positions are whole screen pixels. `color` is display-encoded.
void layoutText(std::string_view text, const TextStyle& style, UiTextAlign align, glm::vec2 boxPosition,
                glm::vec2 boxSize, const glm::vec4& color, std::vector<UiQuad>& out);

} // namespace rm