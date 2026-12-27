// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-15
//  File:        Engine/Renderer/Shaders/Lit/Window.frag
//  Description: Thin glass with view-dependent reflection over the opaque scene. The backend preserves destination alpha.
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceFragment.glsl"

void main()
{
    vec3 tint = uBaseColor.rgb * vColor.rgb * texture(uBaseColorTexture, retroUv(vUv, vAffineUv)).rgb;
    vec3 eye = uCameraPosition.xyz - vWorldPosition;
    vec3 view = eye * inversesqrt(max(dot(eye, eye), 1e-6));
    vec3 normal = normalize(vNormal);
    // One sheet serves both sides. Reflect the incident light about the side visible to this camera.
    if (dot(normal, view) < 0.0)
    {
        normal = -normal;
    }

    vec3 reflected = reflect(-view, normal);
    float horizon = smoothstep(-0.23, 0.21, reflected.y);
    vec3 ground = ambientIrradiance(vec3(0.0, -1.0, 0.0));
    vec3 environment = mix(ground, uAmbientColor.rgb, horizon);
    vec3 base = tint * 0.08;
    vec3 highlights;
    if (uLightingMode == kLightingPerVertex)
    {
        highlights = base * interpolatedIrradiance(normal);
    }
    else
    {
        highlights = shadedSurface(base, vWorldPosition, normal, 0.018);
    }
    vec3 pane = tonemap((environment * tint + highlights) / kPi);
    float cosine = clamp(dot(normal, view), 0.0, 1.0);
    // Two air/glass interfaces, neglecting internal bounces.
    float fresnel = 0.04 + 0.96 * pow(1.0 - cosine, 5.0);
    float opacity = 1.0 - (1.0 - fresnel) * (1.0 - fresnel);
    outColor = vec4(applyFog(pane, vWorldPosition), opacity);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
