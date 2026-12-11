// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Assets/FontBaker.h
//  Description: Checks TrueType and OpenType font files and draws their characters at one pixel size onto an atlas.
// =====================================================================================================================
#pragma once

#include "Engine/Assets/FontFace.h"
#include "Engine/Core/Result.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace rm
{

// Fails with `name` and the reason when `file` is not a font that can be drawn.
[[nodiscard]] Result<void> checkFont(std::span<const uint8_t> file, std::string_view name);

// Draws the font's printable ASCII and Latin-1 characters it has, each `pixelHeight` pixels from the top of its line
// to the bottom (so lines are about that far apart), whole pixels apart on the atlas. The face is meant to be drawn at
// one atlas pixel per screen pixel, so its atlas is sampled without smoothing. Fails when the file is no font or the
// characters do not fit a 2048 x 2048 atlas.
[[nodiscard]] Result<FontFace> bakeFont(std::span<const uint8_t> file, float pixelHeight);

} // namespace rm