// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Grid.glsl
//  Description: Floor grid uniform block. Must match GridUniforms in Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_GRID) uniform GridData
{
    vec4 uGridMinorColor; // linear, alpha = opacity
    vec4 uGridMajorColor;
    float uGridCellSize;
    float uGridMajorEvery;
    float uGridFadeDistance;
};
