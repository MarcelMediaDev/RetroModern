// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/NormalShaded.frag
//  Description: Material colour (base colour x base-colour texture x vertex colour) with debug shading so 3D
//               shapes are readable before real lighting exists: darkened by the angle between the surface and a
//               fixed direction. Not a light; replaced by the lighting system.
// =====================================================================================================================

#version 450 core

#include "Common/Material.glsl"

in vec3 vNormal;
in vec2 vUv;
in vec4 vColor;

layout(location = 0) out vec4 outColor;

const vec3 kShadeDirection = normalize(vec3(0.4, 1.0, 0.3));

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, vUv) * vColor;
    float facing = max(dot(normalize(vNormal), kShadeDirection), 0.0);
    outColor = vec4(albedo.rgb * (0.35 + 0.65 * facing), albedo.a);
}
