// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Frame.glsl
//  Description: Per-frame uniform block (camera matrices and position, sun and ambient light, retro vertex
//               and depth settings, the internal resolution, retro colour settings and fog). Must match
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
    // x = vertex snap grid in internal pixels (0 = off), y = vertex precision in metres (0 = off),
    // z = affine texture mapping amount (0 = perspective-correct, 1 = affine), w = depth precision in metres
    // (0 = off). Used by Common/RetroVertex.glsl and Common/RetroDepth.glsl.
    vec4 uRetroVertex;
    vec4 uInternalSize; // xy = internal resolution in pixels, z = elapsed simulation seconds, w = desaturation
    // x = colour steps per channel (0 = retro colour pass off), y = 1 with dithering. Used by Post/RetroColor.
    vec4 uRetroColor; // z = cinematic strength, w = lens defocus
    // Distance fog, used by Common/Fog.glsl. rgb = linear colour, a = sky amount.
    vec4 uFogColor;
    vec4 uFogRange; // x = start, y = end in metres, z = 1 when the frame has fog
};
