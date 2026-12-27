// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-21
//  File:        Engine/Renderer/Shaders/Lit/Particle.vert
//  Description: Additive soft particles with opaque depth rejection and a feathered UV footprint.
// =====================================================================================================================

#version 450 core

#include "Common/Object.glsl"
#include "Common/RetroVertex.glsl"
layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_UV) in vec2 inUv;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;
out vec3 position;
out vec2 uv;
out vec4 tint;
void main()
{
    vec4 world = uModel * vec4(inPosition, 1.0);
    position = world.xyz;
    uv = inUv;
    tint = inColor;
    gl_Position = retroClipPosition(world);
}
