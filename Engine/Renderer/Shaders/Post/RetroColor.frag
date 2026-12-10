// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Post/RetroColor.frag
//  Description: Retro colour pass: reads the scene image pixel by pixel, encodes it for display (sRGB) and reduces
//               it to the frame's colour depth, optionally with ordered dithering. Writes display-encoded values.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/RetroColor.glsl"

layout(binding = RM_TEX_SCENE_COLOR) uniform sampler2D uSceneColor;

out vec4 outColor;

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec3 color = linearToSrgb(texelFetch(uSceneColor, pixel, 0).rgb);
    float threshold = uRetroColor.y > 0.5 ? bayerThreshold(uvec2(pixel)) : 0.5;
    outColor = vec4(quantizeColor(color, uRetroColor.x, threshold), 1.0);
}
