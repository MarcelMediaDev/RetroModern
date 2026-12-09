// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Sky.glsl
//  Description: Sky uniform block. Must match SkyUniforms in Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_SKY) uniform SkyData
{
    // Camera rotation and projection only (no translation): maps screen positions to view directions.
    mat4 uSkyInverseViewProjection;
    float uSkySunIntensity;
    float uSkyHaze;
    float uSkyExposure;
};
