// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/RetroDepth.glsl
//  Description: Depth precision effect: rounds a fragment's depth to the frame's step in metres from the camera.
//               Surface fragment shaders write `gl_FragDepth = retroDepth(0.0);` inside `#ifdef RM_RETRO_DEPTH`;
//               the renderer builds that variant separately and uses it only while depth precision is on, so the
//               normal program keeps early depth testing.
// =====================================================================================================================

#include "Common/Frame.glsl"

// Reverse-Z depth of a point `distance` metres in front of the camera, and its inverse, from the projection matrix.
float depthOfViewDistance(float distance)
{
    return (uProjection[3][2] - uProjection[2][2] * distance) / distance;
}

float viewDistanceOfDepth(float depth)
{
    return uProjection[3][2] / (depth + uProjection[2][2]);
}

// gl_FragCoord.z rounded to uRetroVertex.w metres (unchanged when 0). `towardsCamera` (a small fraction, >= 0)
// moves the rounded depth that much closer, for helpers drawn on top of surfaces at the same depth.
float retroDepth(float towardsCamera)
{
    float step = uRetroVertex.w;
    if (step <= 0.0)
    {
        return gl_FragCoord.z;
    }
    float rounded = max(round(viewDistanceOfDepth(gl_FragCoord.z) / step) * step, step);
    return clamp(depthOfViewDistance(rounded * (1.0 - towardsCamera)), 0.0, 1.0);
}
