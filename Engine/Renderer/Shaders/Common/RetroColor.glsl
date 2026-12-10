// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/RetroColor.glsl
//  Description: Colour quantisation with ordered 4x4 Bayer dithering, and linear to sRGB encoding. Mirrors
//               Engine/Renderer/RetroColor.cpp; change both together.
// =====================================================================================================================

const uint kBayer4x4[16] = uint[](0u, 8u, 2u, 10u, 12u, 4u, 14u, 6u, 3u, 11u, 1u, 9u, 15u, 7u, 13u, 5u);

// In (0, 1); the pattern repeats every 4 pixels.
float bayerThreshold(uvec2 pixel)
{
    uint index = (pixel.y % 4u) * 4u + pixel.x % 4u;
    return (float(kBayer4x4[index]) + 0.5) / 16.0;
}

// `value` is display-encoded (sRGB) in [0, 1]; `levels` > 0. A threshold of 0.5 rounds to the nearest step.
vec3 quantizeColor(vec3 value, float levels, float threshold)
{
    return clamp(floor(value * levels + threshold) / levels, 0.0, 1.0);
}

vec3 linearToSrgb(vec3 linearColor)
{
    vec3 low = linearColor * 12.92;
    vec3 high = 1.055 * pow(linearColor, vec3(1.0 / 2.4)) - 0.055;
    return mix(high, low, lessThanEqual(linearColor, vec3(0.0031308)));
}
