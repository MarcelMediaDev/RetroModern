// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Debug/NormalShaded.frag
//  Description: Material colour (base colour x base-colour texture x vertex colour) shaded with the frame's sun
//               and ambient light plus light bounced off a grey ground (diffuse only, no shadows), then tone mapped. Debug shading so shapes are
//               readable before the lighting system exists; replaced by it.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/Material.glsl"
#include "Common/Tonemap.glsl"

in vec3 vNormal;
in vec2 vUv;
in vec4 vColor;

layout(location = 0) out vec4 outColor;

const float kPi = 3.14159265;
// Matches the ground colour seen below the horizon in Environment/Sky.frag.
const vec3 kGroundAlbedo = vec3(0.3);

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, vUv) * vColor;
    vec3 normal = normalize(vNormal);
    float facing = max(dot(normal, uSunDirection.xyz), 0.0);

    // Sky light from above, sunlight and sky light bounced off the ground from below.
    vec3 skyLight = uAmbientColor.rgb;
    vec3 groundLight = kGroundAlbedo * (uSunColor.rgb * max(uSunDirection.y, 0.0) + uAmbientColor.rgb);
    vec3 ambient = mix(groundLight, skyLight, 0.5 + 0.5 * normal.y);

    vec3 irradiance = uSunColor.rgb * facing + ambient;
    outColor = vec4(tonemap(albedo.rgb / kPi * irradiance), albedo.a);
}
