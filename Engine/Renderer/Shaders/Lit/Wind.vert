// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Wind.vert
//  Description: Wind surface pass.
// =====================================================================================================================

#version 450 core

#include "Common/Object.glsl"
#include "Common/Lighting.glsl"
#include "Common/RetroVertex.glsl"

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_NORMAL) in vec3 inNormal;
layout(location = RM_ATTRIB_UV) in vec2 inUv;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUv;
noperspective out vec2 vAffineUv;
out vec4 vColor;
// Only used in per-vertex mode: the members of SurfaceLight.
out vec3 vVertexUnshadowedLight;
out vec3 vVertexSunLight;
out vec3 vVertexSpotLights[kMaxShadowedSpotLights];

void main()
{
    vec4 worldPosition = uModel * vec4(inPosition, 1.0);
    float wave = uInternalSize.z * 2.3 + dot(worldPosition.xz, vec2(0.74, 0.41));
    worldPosition.xz += vec2(0.14, 0.061) * (sin(wave) + 0.38 * sin(wave * 2.7)) * inUv.y;
    vWorldPosition = worldPosition.xyz;
    vNormal = mat3(uNormalMatrix) * inNormal;
    vUv = inUv;
    vAffineUv = inUv;
    vColor = inColor;

    SurfaceLight light;
    if (uLightingMode == kLightingPerVertex)
    {
        light = surfaceLight(worldPosition.xyz, normalize(vNormal));
    }
    else
    {
        light.unshadowed = vec3(0.0);
        light.sun = vec3(0.0);
        for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
        {
            light.spots[layer] = vec3(0.0);
        }
    }
    vVertexUnshadowedLight = light.unshadowed;
    vVertexSunLight = light.sun;
    vVertexSpotLights = light.spots;
    gl_Position = retroClipPosition(worldPosition);
}
