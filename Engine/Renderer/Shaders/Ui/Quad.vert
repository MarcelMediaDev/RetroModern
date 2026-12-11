// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Renderer/Shaders/Ui/Quad.vert
//  Description: Interface rectangle: the corners come from the vertex index (6 per rectangle, no vertex buffer).
// =====================================================================================================================

#version 450 core

#include "Common/Ui.glsl"

out vec2 vUv;
out vec4 vColor;

const vec2 kCorners[6] = vec2[](vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 0.0), vec2(1.0, 1.0),
                                vec2(0.0, 1.0));

void main()
{
    UiQuad quad = uUiQuads[gl_VertexID / 6];
    vec2 corner = kCorners[gl_VertexID % 6];
    vec2 pixel = quad.rect.xy + corner * quad.rect.zw;
    gl_Position = vec4(pixel.x / uUiViewport.x * 2.0 - 1.0, 1.0 - pixel.y / uUiViewport.y * 2.0, 0.0, 1.0);
    vUv = mix(quad.uv.xy, quad.uv.zw, corner);
    vColor = quad.color;
}