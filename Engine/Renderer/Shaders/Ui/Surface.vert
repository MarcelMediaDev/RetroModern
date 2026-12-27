// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Shaders/Ui/Surface.vert
//  Description: Project a document surface with the original scene camera and vertex settings.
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
