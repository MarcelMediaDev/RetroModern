// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/View.frag
//  Description: Debug views: wireframe line colour, normals, texture coordinates, distance from the camera, light
//               on a white surface, and where the sun and shadow-casting spot lights are blocked. No fog. The
//               RM_RETRO_DEPTH variant rounds its depth like the surfaces it replaces.
// =====================================================================================================================

#version 450 core

#include "Common/Lighting.glsl"
#include "Common/Tonemap.glsl"
#include "Common/DebugView.glsl"
#include "Common/RetroVertex.glsl"
#include "Common/RetroDepth.glsl"

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUv;
noperspective in vec2 vAffineUv;
in vec3 vVertexUnshadowedLight;
in vec3 vVertexSunLight;
in vec3 vVertexSpotLights[kMaxShadowedSpotLights];

layout(location = 0) out vec4 outColor;

const float kPi = 3.14159265;
const vec3 kWireframeColor = vec3(0.0);
const float kUvCheckerCells = 8.0;
// Distance at which the depth view has faded to about a third.
const float kDepthFadeDistance = 20.0;

vec3 lightingOnly(vec3 normal)
{
    SurfaceLight light;
    if (uLightingMode == kLightingPerVertex)
    {
        light.unshadowed = vVertexUnshadowedLight;
        light.sun = vVertexSunLight;
        light.spots = vVertexSpotLights;
    }
    else
    {
        light = surfaceLight(vWorldPosition, normal);
    }
    return tonemap(shadowedIrradiance(light, vWorldPosition, normal) / kPi);
}

// Product of the shadow of the sun and of every shadow-casting spot light that reaches the point.
float shadowFactor(vec3 normal)
{
    SurfaceLight light = surfaceLight(vWorldPosition, normal);
    float lit = sunShadow(vWorldPosition, normal);
    for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
    {
        if (any(greaterThan(light.spots[layer], vec3(0.0))))
        {
            lit *= spotShadow(layer, vWorldPosition, normal);
        }
    }
    return lit;
}

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 color = vec3(1.0, 0.0, 1.0);
    switch (uDebugView)
    {
    case kDebugViewWireframe:
        color = kWireframeColor;
        break;
    case kDebugViewNormals:
        color = normal * 0.5 + 0.5;
        break;
    case kDebugViewUvs:
    {
        // Shows the coordinates as textures receive them, affine warping included.
        vec2 uv = retroUv(vUv, vAffineUv);
        vec2 cell = floor(uv * kUvCheckerCells);
        float checker = mod(cell.x + cell.y, 2.0);
        color = vec3(fract(uv), 0.0) * mix(0.6, 1.0, checker);
        break;
    }
    case kDebugViewDepth:
        color = vec3(exp(-distance(vWorldPosition, uCameraPosition.xyz) / kDepthFadeDistance));
        break;
    case kDebugViewLightingOnly:
        color = lightingOnly(normal);
        break;
    case kDebugViewShadows:
        color = vec3(shadowFactor(normal));
        break;
    }
    outColor = vec4(color, 1.0);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
