// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Shadows.glsl
//  Description: Shadow map uniform block, shadow map textures and lookups for the sun and shadow-casting spot
//               lights. The block must match ShadowUniforms in Backend/OpenGL/GLShadowMaps.cpp. Maps are reverse-Z
//               (depth 1 nearest the light); 1 means lit, 0 fully in shadow.
// =====================================================================================================================

#include "Common/Frame.glsl"

const int kMaxShadowedSpotLights = 4;

layout(std140, binding = RM_UBO_SHADOWS) uniform ShadowsData
{
    mat4 uSunShadowMatrix;
    mat4 uSpotShadowMatrices[kMaxShadowedSpotLights];
    vec4 uSunShadow; // x = 1 when the sun casts shadows, y = normal offset (m), z/w = fade start/end distance (m)
    vec4 uSpotShadows[kMaxShadowedSpotLights]; // xyz = light position, w = normal offset per metre from the light
    vec4 uShadowFilter; // x = 1 for soft edges, y = sun map texel size, z = spot map texel size (texture coordinates)
};

layout(binding = RM_TEX_SUN_SHADOW) uniform sampler2DShadow uSunShadowMap;
layout(binding = RM_TEX_SPOT_SHADOWS) uniform sampler2DArrayShadow uSpotShadowMaps;

bool insideShadowMap(vec3 coord)
{
    return all(greaterThanEqual(coord, vec3(0.0))) && all(lessThanEqual(coord, vec3(1.0)));
}

// Pair adjacent weights of a sliding five-texel tent. Hardware bilinear comparison
// reconstructs each pair, giving a smooth separable kernel with nine samples.
void shadowTent(vec2 uv, float texel, out vec3 xs, out vec3 ys, out vec3 wx, out vec3 wy)
{
    vec2 p = uv / texel - 0.5;
    vec2 f = fract(p);
    vec2 origin = floor(p) + 0.5;
    wx = vec3(3.0 - 2.0 * f.x, 5.0, 1.0 + 2.0 * f.x);
    wy = vec3(3.0 - 2.0 * f.y, 5.0, 1.0 + 2.0 * f.y);
    xs = (origin.x + vec3(-2, 0, 2) + vec3(2.0 - f.x, 2.0 + f.x, f.x) / wx) * texel;
    ys = (origin.y + vec3(-2, 0, 2) + vec3(2.0 - f.y, 2.0 + f.y, f.y) / wy) * texel;
}
float filterSunShadow(vec3 coord)
{
    float texel = uShadowFilter.y;
    if (uShadowFilter.x == 0.0)
    {
        return texture(uSunShadowMap, vec3((floor(coord.xy / texel) + 0.5) * texel, coord.z));
    }
    vec3 xs, ys, wx, wy;
    shadowTent(coord.xy, texel, xs, ys, wx, wy);
    float lit = 0.0;
    for (int y = 0; y < 3; ++y)
    {
        for (int x = 0; x < 3; ++x)
        {
            lit += wx[x] * wy[y] * texture(uSunShadowMap, vec3(xs[x], ys[y], coord.z));
        }
    }
    return lit / 81.0;
}

float filterSpotShadow(vec3 coord, int layer)
{
    float texel = uShadowFilter.z;
    if (uShadowFilter.x == 0.0)
    {
        return texture(uSpotShadowMaps, vec4((floor(coord.xy / texel) + 0.5) * texel, layer, coord.z));
    }
    vec3 xs, ys, wx, wy;
    shadowTent(coord.xy, texel, xs, ys, wx, wy);
    float lit = 0.0;
    for (int y = 0; y < 3; ++y)
    {
        for (int x = 0; x < 3; ++x)
        {
            lit += wx[x] * wy[y] * texture(uSpotShadowMaps, vec4(xs[x], ys[y], layer, coord.z));
        }
    }
    return lit / 81.0;
}

// `normal` is normalised. The position is pushed along the normal by about a texel so surfaces do not shadow
// themselves.
float sunShadow(vec3 position, vec3 normal, float contactStrength)
{
    if (uSunShadow.x == 0.0)
    {
        return 1.0;
    }
    vec4 clip = uSunShadowMatrix * vec4(position + normal * uSunShadow.y, 1.0);
    vec3 coord = vec3(clip.xy * 0.5 + 0.5, clip.z);
    if (!insideShadowMap(coord))
    {
        return 1.0;
    }
    float cameraDistance = distance(position, uCameraPosition.xyz);
    float fade = smoothstep(uSunShadow.z, uSunShadow.w, cameraDistance);
    float lit = filterSunShadow(coord);
    if (contactStrength > 0.0 && uShadowFilter.x > 0.0 && cameraDistance < 14.0)
    {
        // The wide tent and its normal bias can lose the shadow where a shoe or tyre meets the
        // ground. One bilinear comparison needs less bias. Restore only the darker part of that
        // core, retaining the soft outer penumbra. Avoid grazing surfaces and coarse shadow maps.
        float facing = smoothstep(0.45, 0.85, dot(normal, uSunDirection.xyz));
        float detail = (1.0 - smoothstep(5.0, 14.0, cameraDistance))
                     * (1.0 - smoothstep(0.07, 0.15, uSunShadow.y));
        vec3 core = (uSunShadowMatrix * vec4(position + normal * (0.30 * uSunShadow.y), 1.0)).xyz;
        core.xy = core.xy * 0.5 + 0.5;
        if (facing * detail > 0.0 && insideShadowMap(core))
        {
            float centre = textureLod(uSunShadowMap, core, 0.0);
            lit = mix(lit, min(lit, centre), 0.36 * contactStrength * facing * detail);
        }
    }
    return mix(lit, 1.0, fade);
}

float sunShadow(vec3 position, vec3 normal)
{
    return sunShadow(position, normal, 0.0);
}

float spotShadow(int layer, vec3 position, vec3 normal)
{
    vec4 spot = uSpotShadows[layer];
    vec3 offsetPosition = position + normal * (spot.w * distance(position, spot.xyz));
    vec4 clip = uSpotShadowMatrices[layer] * vec4(offsetPosition, 1.0);
    if (clip.w <= 0.0)
    {
        return 1.0;
    }
    vec3 coord = vec3(clip.xy / clip.w * 0.5 + 0.5, clip.z / clip.w);
    return insideShadowMap(coord) ? filterSpotShadow(coord, layer) : 1.0;
}
