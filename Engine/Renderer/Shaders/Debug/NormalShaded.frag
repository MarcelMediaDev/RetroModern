// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/NormalShaded.frag
//  Description: Debug shading so 3D shapes are readable before real lighting exists: vertex colour darkened by
//               the angle between the surface and a fixed direction. Not a light; replaced by the lighting system.
// =====================================================================================================================

#version 450 core

in vec3 vNormal;
in vec4 vColor;

layout(location = 0) out vec4 outColor;

const vec3 kShadeDirection = normalize(vec3(0.4, 1.0, 0.3));

void main()
{
    float facing = max(dot(normalize(vNormal), kShadeDirection), 0.0);
    outColor = vec4(vColor.rgb * (0.35 + 0.65 * facing), vColor.a);
}
