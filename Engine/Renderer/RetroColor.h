// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RetroColor.h
//  Description: Reference maths of the retro colour pass (colour quantisation with ordered 4x4 Bayer dithering).
//               Shaders/Common/RetroColor.glsl implements the same functions on the GPU; change both together.
// =====================================================================================================================

#pragma once

#include <cstdint>

namespace rm
{

// Number of steps above zero per colour channel the retro colour pass quantises to: 2^bits - 1 for `bits` in
// 1..kMaxColorBitsPerChannel, 255 (the scene target's own precision) when only dithering is on, and 0 when the
// pass is off (bits 0 and no dithering).
[[nodiscard]] uint32_t retroColorLevels(uint32_t colorBitsPerChannel, bool dithering);

// Ordered-dither threshold of the 4x4 Bayer matrix at pixel (x, y), in (0, 1). The pattern repeats every 4 pixels.
[[nodiscard]] float bayerThreshold(uint32_t x, uint32_t y);

// Quantises a display-encoded (sRGB) channel in [0, 1] to `levels` steps (> 0). `threshold` 0.5 rounds to the
// nearest step; Bayer thresholds dither, so neighbouring pixels average to the input value.
[[nodiscard]] float quantizeChannel(float value, uint32_t levels, float threshold);

} // namespace rm
