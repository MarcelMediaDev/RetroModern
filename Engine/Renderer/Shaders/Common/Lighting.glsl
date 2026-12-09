// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Lighting.glsl
//  Description: Diffuse (Lambert) light arriving at a surface: the sun, sky light from above, light bounced off a
//               grey ground from below, and the frame's directional, point and spot lights. surfaceLight() works in
//               the vertex stage (per-vertex lighting) and the fragment stage (per-pixel lighting); shadows are
//               applied per pixel by shadowedIrradiance().
// =====================================================================================================================

#include "Common/Frame.glsl"
#include "Common/Lights.glsl"
#include "Common/Shadows.glsl"

// Matches the ground colour seen below the horizon in Environment/Sky.frag.
const vec3 kGroundAlbedo = vec3(0.3);

// Light arriving at a surface, split by what can block it. Linear and already exposed.
struct SurfaceLight
{
    vec3 unshadowed;                   // sky light, ground bounce and lights without shadows
    vec3 sun;                          // the sun, before its shadow
    vec3 spots[kMaxShadowedSpotLights]; // each shadow-casting spot light, before its shadow
};

vec3 ambientIrradiance(vec3 normal)
{
    vec3 skyLight = uAmbientColor.rgb;
    vec3 groundLight = kGroundAlbedo * (uSunColor.rgb * max(uSunDirection.y, 0.0) + uAmbientColor.rgb);
    return mix(groundLight, skyLight, 0.5 + 0.5 * normal.y);
}

// Inverse-square falloff, smoothly reaching zero at `range`.
float distanceAttenuation(float distance, float range)
{
    float ratio = distance / range;
    float window = clamp(1.0 - ratio * ratio * ratio * ratio, 0.0, 1.0);
    return window * window / max(distance * distance, 0.01);
}

vec3 lightIrradiance(LightData light, vec3 position, vec3 normal)
{
    int type = int(light.directionType.w);
    vec3 direction = light.directionType.xyz;
    if (type == kLightDirectional)
    {
        return light.color.rgb * max(dot(normal, -direction), 0.0);
    }

    vec3 offset = light.positionRange.xyz - position;
    float distance = length(offset);
    vec3 toLight = offset / max(distance, 1e-4);
    float attenuation = distanceAttenuation(distance, light.positionRange.w);
    if (type == kLightSpot)
    {
        attenuation *= smoothstep(light.spotCosines.x, light.spotCosines.y, dot(-toLight, direction));
    }
    return light.color.rgb * attenuation * max(dot(normal, toLight), 0.0);
}

// Light arriving at a surface at `position` facing `normal` (normalised), without shadows.
SurfaceLight surfaceLight(vec3 position, vec3 normal)
{
    SurfaceLight light;
    light.unshadowed = ambientIrradiance(normal);
    light.sun = uSunColor.rgb * max(dot(normal, uSunDirection.xyz), 0.0);
    for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
    {
        light.spots[layer] = vec3(0.0);
    }
    for (int index = 0; index < uLightCount; ++index)
    {
        vec3 irradiance = lightIrradiance(uLights[index], position, normal);
        int shadowLayer = int(uLights[index].spotCosines.z);
        if (shadowLayer >= 0)
        {
            light.spots[shadowLayer] += irradiance;
        }
        else
        {
            light.unshadowed += irradiance;
        }
    }
    return light;
}

// Fragment stage: total light after shadows. `light` may come from surfaceLight() at another point (the vertices).
vec3 shadowedIrradiance(SurfaceLight light, vec3 position, vec3 normal)
{
    vec3 irradiance = light.unshadowed + light.sun * sunShadow(position, normal);
    for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
    {
        if (any(greaterThan(light.spots[layer], vec3(0.0))))
        {
            irradiance += light.spots[layer] * spotShadow(layer, position, normal);
        }
    }
    return irradiance;
}
