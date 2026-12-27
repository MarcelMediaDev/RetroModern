// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Shaders/Ui/Surface.frag
//  Description: Resolve document meshes on a separate pixel grid against the internal reverse-Z depth.
// =====================================================================================================================

#version 450 core

#include "Common/Material.glsl"
#include "Common/Fog.glsl"
#include "Common/RetroColor.glsl"

layout(binding = RM_TEX_SCENE_DEPTH) uniform sampler2D uSceneDepth;
layout(location = 0) uniform vec4 uViewport;
layout(location = 1) uniform vec2 uDocumentGrid;

in vec3 position;
in vec2 uv;
in vec4 tint;
layout(location = 0) out vec4 outColor;

void main()
{
    vec2 local = gl_FragCoord.xy - uViewport.xy;
    vec2 pixel = local * uInternalSize.xy / uViewport.zw;
    // Evaluate this triangle's depth plane at the corresponding internal sample centre. Directly
    // comparing fragment Z would self-occlude oblique screens on half of each upscaled pixel.
    vec2 delta = (floor(pixel) + 0.5 - pixel) * uViewport.zw / uInternalSize.xy;
    vec2 gradient = vec2(dFdx(gl_FragCoord.z), dFdy(gl_FragCoord.z));
    float screenZ = gl_FragCoord.z + dot(delta, gradient);
    float sceneZ = texelFetch(uSceneDepth, ivec2(pixel), 0).r;
    // Sample the projected page at each document pixel centre. Take derivatives before snapping
    // so mip selection stays stable across repeated samples and at the edges of the pixel blocks.
    vec2 stepSize = uViewport.zw / uDocumentGrid;
    vec2 offset = (floor(local / stepSize) + 0.5) * stepSize - local;
    vec2 dx = dFdx(uv);
    vec2 dy = dFdy(uv);
    vec2 pageUv = uv + dx * offset.x + dy * offset.y;
    // Keep fine strokes from washing out at the intermediate resolution.
    vec2 footprint = stepSize.y > 1.0 ? stepSize * 0.72 : stepSize;
    vec3 color = textureGrad(uBaseColorTexture, pageUv, dx * footprint.x, dy * footprint.y).rgb;
    color *= uBaseColor.rgb * tint.rgb;
    if (sceneZ > screenZ + max(1e-7, sceneZ * 0.00005))
        discard;

    vec2 q = pageUv - 0.5;
    float reflection = 0.009 * smoothstep(0.15, 0.55, q.x - q.y);
    color = color * (1.0 - 0.12 * dot(q, q)) + vec3(0.002, 0.003, 0.005) + reflection;
    outColor = vec4(linearToSrgb(clamp(applyFog(color, position), 0.0, 1.0)), 1.0);
}
