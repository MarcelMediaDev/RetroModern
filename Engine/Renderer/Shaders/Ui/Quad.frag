// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Renderer/Shaders/Ui/Quad.frag
//  Description: Interface rectangle: its colour times the texture, as stored (no colour space conversion).
// =====================================================================================================================

#version 450 core

layout(binding = RM_TEX_BASE_COLOR) uniform sampler2D uUiTexture;

in vec2 vUv;
in vec4 vColor;

out vec4 outColor;

void main()
{
    outColor = texture(uUiTexture, vUv) * vColor;
}