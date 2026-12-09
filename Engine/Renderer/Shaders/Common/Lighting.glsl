// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Lighting.glsl
//  Description: Diffuse (Lambert) light arriving at a surface: the sun, sky light from above, light bounced off a
//               grey ground from below, and the frame's directional, point and spot lights. Usable from the vertex
//               stage (per-vertex lighting) and the fragment stage (per-pixel lighting).
// =====================================================================================================================

#include "Common/Frame.glsl"
#include "Common/Lights.glsl"

// Matches the ground colour seen below the horizon in Environment/Sky.frag.
const vec3 kGroundAlbedo = vec3(0.3);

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

// Total light arriving at a surface at `position` facing `normal` (normalised). Linear and already exposed.
vec3 surfaceIrradiance(vec3 position, vec3 normal)
{
    vec3 irradiance = uSunColor.rgb * max(dot(normal, uSunDirection.xyz), 0.0) + ambientIrradiance(normal);
    for (int index = 0; index < uLightCount; ++index)
    {
        irradiance += lightIrradiance(uLights[index], position, normal);
    }
    return irradiance;
}
