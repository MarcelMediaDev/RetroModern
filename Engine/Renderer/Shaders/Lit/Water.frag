// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Water.frag
//  Description: Water surface pass.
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
    vec2 p = position.xz;
    vec2 flow = vec2(0.057, 0.21) * t;
    vec2 a = texture(uBaseColorTexture, p * vec2(0.13, 0.22) + flow * 0.31).rg;
    vec2 b = texture(uBaseColorTexture, p.yx * vec2(0.31, 0.11) - flow.yx * 0.24).gr;
    vec2 slope = (a - b) * 0.58;
    vec3 v = normalize(uCameraPosition.xyz - position);
    vec3 r = reflect(-v, normalize(vec3(slope.x, 1.0, slope.y)));
    float rim = pow(1.0 - clamp(v.y + slope.y * 0.5, 0.0, 1.0), 3.0);
    float streak = pow(max(dot(r, normalize(vec3(0.11, 0.29, -0.95))), 0.0), 128.0);
    vec3 water = mix(uBaseColor.rgb * tint.rgb, vec3(0.019, 0.083, 0.24), rim * 0.7);
    water += vec3(0.31, 0.61, 0.94) * streak * (0.035 + 0.93 * smoothstep(0.036, 0.18, slope.x));
    water += vec3(0.08, 0.18, 0.24) * smoothstep(0.11, 0.26, slope.y);
    outColor = vec4(applyFog(water, position), 1.0);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
