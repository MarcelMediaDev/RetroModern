// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Material.glsl
//  Description: Per-material uniform block and textures. The block must match MaterialUniforms in
//               Backend/OpenGL/GLRenderer.cpp. Colours are linear; sRGB textures are decoded when sampled.
// =====================================================================================================================

layout(std140, binding = RM_UBO_MATERIAL) uniform MaterialData
{
    vec4 uBaseColor;
};

layout(binding = RM_TEX_BASE_COLOR) uniform sampler2D uBaseColorTexture;
