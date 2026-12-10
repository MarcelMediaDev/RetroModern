// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RetroColor.cpp
//  Description: Colour quantisation and 4x4 Bayer dithering reference maths, mirrored by
//               Shaders/Common/RetroColor.glsl.
// =====================================================================================================================

#include "Engine/Renderer/RetroColor.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace rm
{

namespace
{

constexpr uint32_t kSceneTargetLevels = 255;
constexpr uint32_t kBayerSize = 4;
constexpr std::array<uint32_t, kBayerSize * kBayerSize> kBayer4x4{
    0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5,
};

} // namespace

uint32_t retroColorLevels(uint32_t colorBitsPerChannel, bool dithering)
{
    if (colorBitsPerChannel > 0)
    {
        return (1u << colorBitsPerChannel) - 1u;
    }
    return dithering ? kSceneTargetLevels : 0;
}

float bayerThreshold(uint32_t x, uint32_t y)
{
    const uint32_t index = (y % kBayerSize) * kBayerSize + x % kBayerSize;
    return (static_cast<float>(kBayer4x4[index]) + 0.5f) / static_cast<float>(kBayer4x4.size());
}

float quantizeChannel(float value, uint32_t levels, float threshold)
{
    const auto steps = static_cast<float>(levels);
    return std::clamp(std::floor(value * steps + threshold) / steps, 0.0f, 1.0f);
}

} // namespace rm
