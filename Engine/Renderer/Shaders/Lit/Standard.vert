// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.vert
//  Description: Transforms vertices (with the retro vertex snapping and precision) and forwards world position,
//               normal, perspective-correct and affine texture coordinates and vertex colour. In
//               per-vertex lighting mode it also computes the light arriving at the vertex (shadows are applied
//               per pixel).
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
