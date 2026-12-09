// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.frag
//  Description: Standard lit surface: material colour (base colour x base-colour texture x vertex colour) times the
//               diffuse light from Common/Lighting.glsl, per pixel or interpolated from the vertices, tone mapped.
// =====================================================================================================================

#version 450 core

#include "Common/Material.glsl"
#include "Common/Lighting.glsl"
#include "Common/Tonemap.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUv;
in vec4 vColor;
in vec3 vVertexIrradiance;

layout(location = 0) out vec4 outColor;

const float kPi = 3.14159265;

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, vUv) * vColor;
    vec3 irradiance = uLightingMode == kLightingPerVertex ? vVertexIrradiance
                                                          : surfaceIrradiance(vWorldPosition, normalize(vNormal));
    outColor = vec4(tonemap(albedo.rgb / kPi * irradiance), albedo.a);
}
