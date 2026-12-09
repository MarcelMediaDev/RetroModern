// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Lights.glsl
//  Description: Per-frame light list and lighting mode. Must match LightUniforms / LightsUniforms and the LightType
//               and LightingMode values in Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

const int kMaxLights = 16;

const int kLightDirectional = 0;
const int kLightPoint = 1;
const int kLightSpot = 2;

const int kLightingPerPixel = 0;
const int kLightingPerVertex = 1;

struct LightData
{
    vec4 positionRange;  // xyz = world position, w = range
    vec4 directionType;  // xyz = normalised direction the light shines, w = light type
    vec4 color;          // rgb = linear colour x intensity x exposure
    vec4 spotCosines;    // x = cos(outer cone angle), y = cos(inner cone angle), z = shadow map layer or -1
};

layout(std140, binding = RM_UBO_LIGHTS) uniform LightsData
{
    LightData uLights[kMaxLights];
    int uLightCount;
    int uLightingMode;
};
