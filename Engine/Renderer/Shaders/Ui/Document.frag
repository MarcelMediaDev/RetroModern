// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Shaders/Ui/Document.frag
//  Description: Composite premultiplied document colours with generated coverage atlases.
// =====================================================================================================================

#version 450 core

layout(binding = RM_TEX_BASE_COLOR) uniform sampler2D uAtlas;
in vec2 uv;
in vec4 tint;
flat in int view;
layout(location = 0) out vec4 outColor;

void main()
{
    vec4 texel = texture(uAtlas, uv);
    if (view != 0)
        texel.a = 1.0;
    outColor = tint * texel;
}
