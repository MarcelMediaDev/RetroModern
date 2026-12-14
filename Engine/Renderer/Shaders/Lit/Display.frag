// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Display.frag
//  Description: Display surface pass.
// =====================================================================================================================

#version 450 core

#include "Common/Material.glsl"
#include "Common/Fog.glsl"
#include "Common/RetroDepth.glsl"
in vec3 position;
in vec2 uv;
in vec4 tint;
layout(location = 0) out vec4 outColor;
void main()
{
    float t = uInternalSize.z;
    vec3 pixel = texture(uBaseColorTexture, uv).rgb * uBaseColor.rgb * tint.rgb;
    vec2 q = uv - 0.5;
    float band = fract(uv.y + t * 0.12);
    float glass = 0.026 * smoothstep(0.15, 0.55, q.x - q.y);
    float scan = 0.024 * cos(uv.y * 1650.0) * max(0.0, 1.0 - fwidth(uv.y) * 300.0);
    vec3 light = pixel * (1.0 - 0.23 * dot(q, q) + scan + 0.046 * smoothstep(0.88, 1.0, band));
    outColor = vec4(applyFog(light + vec3(0.009, 0.016, 0.032) + glass, position), 1.0);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
