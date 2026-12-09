// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/VertexColor.vert
//  Description: Passes clip-space positions through unchanged and forwards per-vertex colour. Used by the
//               Phase 1 test triangle to verify the rendering path.
// =====================================================================================================================

#version 450 core

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;

out vec4 vColor;

void main()
{
    vColor = inColor;
    gl_Position = vec4(inPosition, 1.0);
}
