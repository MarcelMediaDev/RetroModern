// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-21
//  File:        Engine/Renderer/Shaders/Lit/Particle.frag
//  Description: Additive soft particles with opaque depth rejection and a feathered UV footprint.
// =====================================================================================================================

#version 450 core

#include "Common/Material.glsl"
#include "Common/Fog.glsl"
#include "Common/RetroDepth.glsl"
in vec3 position;
in vec2 uv;
in vec4 tint;
layout(location = 0) out vec4 outColor;
layout(binding = RM_TEX_SCENE_DEPTH) uniform sampler2D uSceneDepth;

void main()
{
    vec4 pigment = texture(uBaseColorTexture, uv) * uBaseColor * tint;
    float surface = texelFetch(uSceneDepth, ivec2(gl_FragCoord.xy), 0).r;
    float particle = retroDepth(0.0);
    if (particle <= surface)
    {
        discard;
    }
    float separation = viewDistanceOfDepth(surface) - viewDistanceOfDepth(particle);
    float contact = smoothstep(0.0, 0.48, separation);
    // Full UV quads give a luminous core with a long falloff. Mesh sparks can use the centre UV.
    vec2 q = 2.0 * uv - 1.0;
    float radius2 = dot(q, q);
    float feather = (1.0 - smoothstep(0.0, 1.0, radius2)) * exp2(-5.0 * radius2);
    outColor = vec4(pigment.rgb, pigment.a * feather * contact * (1.0 - fogAmount(position)));
}
