// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Renderer/Shaders/Common/Ui.glsl
//  Description: Interface pass data. Must match GpuQuad in Backend/OpenGL/GLUiPass.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_UI) uniform UiData
{
    vec4 uUiViewport; // x, y: the frame size in pixels
};

struct UiQuad
{
    vec4 rect; // x, y, width, height in pixels from the top-left corner
    vec4 uv;   // top-left (u, v), bottom-right (u, v)
    vec4 color;
};

layout(std430, binding = RM_SSBO_UI_QUADS) readonly buffer UiQuads
{
    UiQuad uUiQuads[];
};