// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-15
//  File:        Engine/Renderer/Shaders/Common/SurfaceFragment.glsl
//  Description: Shared varyings and lighting for lit surfaces.
// =====================================================================================================================

#include "Common/Material.glsl"
#include "Common/Lighting.glsl"
#include "Common/Tonemap.glsl"
#include "Common/RetroVertex.glsl"
#include "Common/RetroDepth.glsl"
#include "Common/Fog.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUv;
noperspective in vec2 vAffineUv;
in vec4 vColor;
in vec3 vVertexUnshadowedLight;
in vec3 vVertexSunLight;
in vec3 vVertexSpotLights[kMaxShadowedSpotLights];

layout(location = 0) out vec4 outColor;

const float kPi = 3.14159265;

vec3 interpolatedIrradiance(vec3 normal)
{
    SurfaceLight light;
    light.unshadowed = vVertexUnshadowedLight;
    light.sun = vVertexSunLight;
    light.spots = vVertexSpotLights;
    return shadowedIrradiance(light, vWorldPosition, normal);
}

// Standard and Wind share the original diffuse response unless the scene opts into cinematic lighting.
vec4 standardSurface(vec4 albedo, vec3 normal)
{
    vec3 radiance;
    if (uLightingMode == kLightingPerVertex)
        radiance = albedo.rgb / kPi * interpolatedIrradiance(normal);
    else if (uRetroColor.z > 0.0)
        radiance = shadedSurface(albedo.rgb, vWorldPosition, normal, 0.13) / kPi;
    else
        radiance = albedo.rgb / kPi * shadowedIrradiance(surfaceLight(vWorldPosition, normal), vWorldPosition, normal);
    return vec4(applyFog(tonemap(radiance), vWorldPosition), uRetroColor.z > 0.0 ? 1.0 : albedo.a);
}
