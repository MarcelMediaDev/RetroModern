// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Frame.glsl
//  Description: Per-frame uniform block (camera matrices and position). Must match FrameUniforms in
//               Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_FRAME) uniform FrameData
{
    mat4 uView;
    mat4 uProjection;
    mat4 uViewProjection;
    vec4 uCameraPosition; // xyz = world position, w unused
};
