// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.frag
//  Description: Standard lit surface: material colour (base colour x base-colour texture x vertex colour) times the
//               diffuse light from Common/Lighting.glsl, per pixel or interpolated from the vertices, with shadows
//               applied per pixel, tone mapped and fogged. The RM_RETRO_DEPTH variant rounds its depth.
// =====================================================================================================================

#version 450 core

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

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, retroUv(vUv, vAffineUv)) * vColor;
    vec3 normal = normalize(vNormal);
    SurfaceLight light;
    if (uLightingMode == kLightingPerVertex)
    {
        light.unshadowed = vVertexUnshadowedLight;
        light.sun = vVertexSunLight;
        light.spots = vVertexSpotLights;
    }
    else
    {
        light = surfaceLight(vWorldPosition, normal);
    }
    vec3 irradiance = shadowedIrradiance(light, vWorldPosition, normal);
    outColor = vec4(applyFog(tonemap(albedo.rgb / kPi * irradiance), vWorldPosition), albedo.a);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
