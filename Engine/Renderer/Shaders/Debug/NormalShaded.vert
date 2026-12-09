// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/NormalShaded.vert
//  Description: Transforms vertices by the object and camera matrices and forwards the world-space normal and
//               vertex colour for the debug shading in NormalShaded.frag.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/Object.glsl"

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(location = RM_ATTRIB_NORMAL) in vec3 inNormal;
layout(location = RM_ATTRIB_COLOR) in vec4 inColor;

out vec3 vNormal;
out vec4 vColor;

void main()
{
    vNormal = mat3(uNormalMatrix) * inNormal;
    vColor = inColor;
    gl_Position = uViewProjection * uModel * vec4(inPosition, 1.0);
}
