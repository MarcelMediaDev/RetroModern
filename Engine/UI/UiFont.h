// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/UI/UiFont.h
//  Description: The built-in pixel font, which the interface draws with when a Text has no font of its own. It needs no
//               files.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/FontFace.h"

namespace rm
{

// The height of one line of the built-in pixel font, in its own pixels: text of any size is drawn with whole-number
// multiples of this.
inline constexpr float kPixelFontCell = 8.0f;

// The built-in 5x7 pixel font for the characters from space to ~ (ASCII 32 to 126), made once.
[[nodiscard]] const FontFace& pixelFont();

} // namespace rm