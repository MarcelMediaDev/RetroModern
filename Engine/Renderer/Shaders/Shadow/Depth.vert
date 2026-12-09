// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Shadow/Depth.vert
//  Description: Shadow map pass: transforms vertices into the light's view. The ShadowPass block must match
//               ShadowPassUniforms in Backend/OpenGL/GLShadowMaps.cpp.
// =====================================================================================================================

#version 450 core

#include "Common/Object.glsl"

layout(std140, binding = RM_UBO_SHADOW_PASS) uniform ShadowPassData
{
    mat4 uShadowViewProjection;
};

layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;

void main()
{
    gl_Position = uShadowViewProjection * uModel * vec4(inPosition, 1.0);
}
