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

// Hard: the single texel under the point. Soft: nine bilinear comparisons around it.
float filterSunShadow(vec3 coord)
{
    float texel = uShadowFilter.y;
    if (uShadowFilter.x == 0.0)
    {
        return texture(uSunShadowMap, vec3((floor(coord.xy / texel) + 0.5) * texel, coord.z));
    }
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            lit += texture(uSunShadowMap, vec3(coord.xy + vec2(x, y) * texel, coord.z));
        }
    }
    return lit / 9.0;
}

float filterSpotShadow(vec3 coord, int layer)
{
    float texel = uShadowFilter.z;
    if (uShadowFilter.x == 0.0)
    {
        return texture(uSpotShadowMaps, vec4((floor(coord.xy / texel) + 0.5) * texel, layer, coord.z));
    }
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            lit += texture(uSpotShadowMaps, vec4(coord.xy + vec2(x, y) * texel, layer, coord.z));
        }
    }
    return lit / 9.0;
}

// `normal` is normalised. The position is pushed along the normal by about a texel so surfaces do not shadow
// themselves.
float sunShadow(vec3 position, vec3 normal)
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
    float fade = smoothstep(uSunShadow.z, uSunShadow.w, distance(position, uCameraPosition.xyz));
    return mix(filterSunShadow(coord), 1.0, fade);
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
