// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/View.vert
//  Description: Debug views: transforms vertices like Lit/Standard (retro snapping and precision included) and
//               forwards world position, normal and texture coordinates. For the lighting-only view in
//               per-vertex lighting mode it also computes the light arriving at the vertex, like Lit/Standard.
// =====================================================================================================================

#version 450 core

#include "Common/Object.glsl"
#include "Common/Lighting.glsl"
#include "Common/DebugView.glsl"
#include "Common/RetroVertex.glsl"

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_NORMAL) in vec3 inNormal;
layout(location = RM_ATTRIB_UV) in vec2 inUv;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUv;
noperspective out vec2 vAffineUv;
// Only used by the lighting-only view in per-vertex mode: the members of SurfaceLight.
out vec3 vVertexUnshadowedLight;
out vec3 vVertexSunLight;
out vec3 vVertexSpotLights[kMaxShadowedSpotLights];

void main()
{
    vec4 worldPosition = uModel * vec4(inPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    vNormal = mat3(uNormalMatrix) * inNormal;
    vUv = inUv;
    vAffineUv = inUv;

    SurfaceLight light;
    if (uDebugView == kDebugViewLightingOnly && uLightingMode == kLightingPerVertex)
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
