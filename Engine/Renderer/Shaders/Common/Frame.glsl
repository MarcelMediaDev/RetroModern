// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Frame.glsl
//  Description: Per-frame uniform block (camera matrices and position, sun and ambient light). Must match
//               FrameUniforms in Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_FRAME) uniform FrameData
{
    mat4 uView;
    mat4 uProjection;
    mat4 uViewProjection;
    vec4 uCameraPosition; // xyz = world position, w unused
    // Scene light from the sky (or a neutral light when the frame has no sky). Colours are linear and exposed.
    vec4 uSunDirection; // xyz = normalised direction towards the sun
    vec4 uSunColor;     // rgb = sunlight reaching the ground; zero when the sun is below the horizon
    vec4 uAmbientColor; // rgb = sky light falling on an upward-facing surface
};
