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
#include "Common/Lights.glsl"
#include "Common/Fog.glsl"
#include "Common/RetroDepth.glsl"
in vec3 position;
in vec2 uv;
in vec4 tint;
layout(location = 0) out vec4 outColor;

// A rough water surface stretches point highlights down the view direction.
// Compare horizontal bearings separately so distant highlights remain narrow.
vec3 reflectedLights(vec3 view, vec2 slope)
{
    vec3 result = vec3(0.0);
    vec2 bearing = -view.xz / max(length(view.xz), 0.001);
    vec2 across = vec2(-bearing.y, bearing.x);
    for (int i = 0; i < uLightCount; ++i)
    {
        LightData light = uLights[i];
        if (int(light.directionType.w) != kLightPoint)
            continue;
        vec3 offset = light.positionRange.xyz - position;
        float d2 = dot(offset, offset);
        float range2 = light.positionRange.w * light.positionRange.w;
        if (offset.y <= 0.0 || d2 >= range2 || dot(offset.xz, bearing) <= 0.0)
            continue;
        vec3 l = offset * inversesqrt(max(d2, 0.001));
        float side = dot(l.xz, across) + dot(slope, across) * 0.43;
        float vertical = l.y - view.y + dot(slope, bearing) * 2.0;
        float window = 1.0 - d2 / range2;
        float specular = exp2(-1150.0 * side * side - 21.0 * vertical * vertical);
        result += light.color.rgb * (specular * window * window / max(d2, 1.0));
    }
    return result / (1.0 + result);
}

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
    vec3 body = uBaseColor.rgb * tint.rgb;
    vec3 sky = vec3(0.019, 0.083, 0.24);
    if (uRetroColor.z > 0.0)
        sky = mix(vec3(0.006, 0.019, 0.045), sky, smoothstep(0.0, 0.15, body.b));
    vec3 water = mix(body, sky, rim * 0.7);
    water += vec3(0.31, 0.61, 0.94) * streak * (0.035 + 0.93 * smoothstep(0.036, 0.18, slope.x));
    water += vec3(0.08, 0.18, 0.24) * smoothstep(0.11, 0.26, slope.y);
    float mask = 1.0;
    if (uRetroColor.z > 0.0)
    {
        water += reflectedLights(v, slope);
        mask = clamp(0.25 + slope.y * 1.35, 0.01, 0.49);
    }
    outColor = vec4(maskedGround(applyFog(water, position), position), mask);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
