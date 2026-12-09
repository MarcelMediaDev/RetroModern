// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Environment/Grid.vert
//  Description: Floor grid quad on Y = 0, centred under the camera and reaching the fade distance. Generated from
//               gl_VertexID (6 vertices, no vertex buffer).
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/Grid.glsl"

out vec3 vWorldPosition;

const vec2 kCorners[6] = vec2[](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, -1.0), vec2(1.0, 1.0),
                                vec2(-1.0, 1.0));

void main()
{
    vec2 position = uCameraPosition.xz + kCorners[gl_VertexID] * uGridFadeDistance;
    vWorldPosition = vec3(position.x, 0.0, position.y);
    gl_Position = uViewProjection * vec4(vWorldPosition, 1.0);
}
