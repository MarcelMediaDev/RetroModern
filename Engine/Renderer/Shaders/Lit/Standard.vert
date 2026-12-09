// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.vert
//  Description: Transforms vertices and forwards world position, normal, texture coordinate and vertex colour. In
//               per-vertex lighting mode it also computes the light arriving at the vertex.
// =====================================================================================================================

#version 450 core

#include "Common/Object.glsl"
#include "Common/Lighting.glsl"

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_NORMAL) in vec3 inNormal;
layout(location = RM_ATTRIB_UV) in vec2 inUv;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUv;
out vec4 vColor;
out vec3 vVertexIrradiance; // only used in per-vertex mode

void main()
{
    vec4 worldPosition = uModel * vec4(inPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    vNormal = mat3(uNormalMatrix) * inNormal;
    vUv = inUv;
    vColor = inColor;
    vVertexIrradiance =
        uLightingMode == kLightingPerVertex ? surfaceIrradiance(worldPosition.xyz, normalize(vNormal)) : vec3(0.0);
    gl_Position = uViewProjection * worldPosition;
}
