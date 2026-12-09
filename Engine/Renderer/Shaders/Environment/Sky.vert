// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Environment/Sky.vert
//  Description: Screen-covering triangle at the far depth (0 under reverse-Z), generated from gl_VertexID, that
//               forwards the world-space view direction of each corner.
// =====================================================================================================================

#version 450 core

#include "Common/Sky.glsl"

out vec3 vDirection;

const vec2 kCorners[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));

void main()
{
    vec2 corner = kCorners[gl_VertexID];
    vec4 nearPoint = uSkyInverseViewProjection * vec4(corner, 1.0, 1.0);
    vDirection = nearPoint.xyz / nearPoint.w;
    gl_Position = vec4(corner, 0.0, 1.0);
}
