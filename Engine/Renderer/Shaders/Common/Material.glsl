// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Material.glsl
//  Description: Per-material uniform block and textures. The block must match MaterialUniforms in
//               Backend/OpenGL/GLRenderer.cpp. Colours are linear; sRGB textures are decoded when sampled.
// =====================================================================================================================

layout(std140, binding = RM_UBO_MATERIAL) uniform MaterialData
{
    vec4 uBaseColor;
};

layout(binding = RM_TEX_BASE_COLOR) uniform sampler2D uBaseColorTexture;

#ifdef RM_TEX_GROUND_MASK
#include "Common/Object.glsl"
layout(binding = RM_TEX_GROUND_MASK) uniform sampler2D uGroundVisibility;
#endif

vec3 maskedGround(vec3 color, vec3 world)
{
#ifdef RM_TEX_GROUND_MASK
    if (uGroundMask.z > 0.0)
    {
        // Cubic B-spline reconstruction using four bilinear reads.
        vec2 p = world.xz - uGroundMask.xy;
        vec2 f = fract(p);
        vec2 g = 1.0 - f;
        vec2 a = g * g * g / 6.0;
        vec2 b = (4.0 - 6.0 * f * f + 3.0 * f * f * f) / 6.0;
        vec2 d = f * f * f / 6.0;
        vec2 left = a + b;
        vec2 base = floor(p) + 0.5;
        vec2 lo = (base - a / left) * uGroundMask.z;
        vec2 hi = (base + 1.0 + d / (1.0 - left)) * uGroundMask.z;
        vec2 nearRow = mix(texture(uGroundVisibility, vec2(hi.x, lo.y)).rg,
                           texture(uGroundVisibility, lo).rg, left.x);
        vec2 farRow = mix(texture(uGroundVisibility, hi).rg,
                          texture(uGroundVisibility, vec2(lo.x, hi.y)).rg, left.x);
        vec2 history = mix(farRow, nearRow, left.y);
        float shade = mix(history.x, history.y, uGroundMask.w);
        return mix(color, vec3(0.0015, 0.005, 0.014), shade);
    }
#endif
    return color;
}
