// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-15
//  File:        Engine/Renderer/Shaders/Lit/Glazing.frag
//  Description: Opaque, tinted glass with broad local highlights and a view-dependent sky and ground reflection.
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceFragment.glsl"

void main()
{
    // Small variations in the ordinary colour map represent deposits on the glass.
    vec3 sampleColor = texture(uBaseColorTexture, retroUv(vUv, vAffineUv)).rgb;
    float clarity = clamp(dot(sampleColor, vec3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    vec3 base = uBaseColor.rgb * vColor.rgb * mix(vec3(0.28), sampleColor, 0.72);
    vec3 normal = normalize(vNormal);
    vec3 eye = uCameraPosition.xyz - vWorldPosition;
    vec3 view = eye * inversesqrt(max(dot(eye, eye), 1e-6));
    vec3 shaded;
    if (uLightingMode == kLightingPerVertex)
    {
        shaded = base * interpolatedIrradiance(normal);
    }
    else
    {
        // GGX roughness from 0.46 on dusty areas to 0.34 on clean glass.
        shaded = shadedSurface(base, vWorldPosition, normal, mix(0.045, 0.0134, clarity));
    }

    // Approximate the reflected hemisphere using the exposed sky and ground already in the frame.
    // Keep lamp highlights from shadedSurface independent of this environment contribution.
    vec3 reflected = reflect(-view, normal);
    float horizon = smoothstep(-0.19, 0.23, reflected.y);
    vec3 ground = ambientIrradiance(vec3(0.0, -1.0, 0.0));
    vec3 environment = mix(ground, uAmbientColor.rgb, horizon);
    float cosine = clamp(abs(dot(normal, view)), 0.0, 1.0);
    float fresnel = 0.04 + 0.96 * pow(1.0 - cosine, 5.0);
    float reflection = fresnel * mix(0.68, 1.0, clarity);
    shaded += reflection * (environment - base * ambientIrradiance(normal));

    outColor = vec4(applyFog(tonemap(max(shaded, vec3(0.0)) / kPi), vWorldPosition), 1.0);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
