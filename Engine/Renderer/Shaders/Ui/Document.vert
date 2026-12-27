// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Shaders/Ui/Document.vert
//  Description: Transform retained page geometry from top-left document pixels to the screen texture.
// =====================================================================================================================

#version 450 core

layout(location = RM_ATTRIB_POSITION) in vec2 inPosition;
layout(location = RM_ATTRIB_UV) in vec2 inUv;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;
layout(location = 0) uniform mat4 uDocument;
layout(location = 4) uniform vec2 uOffset;
// Set while drawing a rendered view, which is stored bottom row first.
layout(location = 5) uniform int uView;

out vec2 uv;
out vec4 tint;
flat out int view;

void main()
{
    gl_Position = uDocument * vec4(inPosition + uOffset, 0.0, 1.0);
    gl_Position.z = 0.0;
    uv = uView != 0 ? vec2(inUv.x, 1.0 - inUv.y) : inUv;
    tint = inColor;
    view = uView;
}
