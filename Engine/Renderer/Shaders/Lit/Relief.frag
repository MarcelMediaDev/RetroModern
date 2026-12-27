// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-15
//  File:        Engine/Renderer/Shaders/Lit/Relief.frag
//  Description: Reconstruct surface detail from one linear texture containing normal XY, base intensity and roughness.
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceFragment.glsl"

// Construct the cotangent frame from the interpolated surface, including the handedness of mirrored UVs.
// Scale both axes together to preserve their relative lengths. Fade back to the geometric normal when a
// pixel covers many texels, when the chart collapses to a line, or beyond the useful distance for relief.
vec3 reliefNormal(vec3 normal, vec2 uv, vec2 slope)
{
    vec3 px = dFdx(vWorldPosition);
    vec3 py = dFdy(vWorldPosition);
    vec2 ux = dFdx(uv);
    vec2 uy = dFdy(uv);
    vec2 size = vec2(textureSize(uBaseColorTexture, 0));
    vec2 tx = ux * size;
    vec2 ty = uy * size;
    float footprint2 = max(dot(tx, tx), dot(ty, ty));
    vec3 eye = uCameraPosition.xyz - vWorldPosition;
    float weight = (1.0 - smoothstep(16.0, 1024.0, footprint2))
                 * (1.0 - smoothstep(24.0 * 24.0, 80.0 * 80.0, dot(eye, eye)));

    float det = ux.x * uy.y - ux.y * uy.x;
    float area2 = dot(ux, ux) * dot(uy, uy);
    float slope2 = dot(slope, slope);
    // An absent texture samples white: its (1, 1) slope is outside the unit disk.
    if (weight <= 0.0 || det * det <= 1e-8 * area2 || slope2 > 1.02)
    {
        return normal;
    }

    vec3 acrossX = cross(py, normal);
    vec3 acrossY = cross(normal, px);
    vec3 tangent = acrossX * ux.x + acrossY * uy.x;
    vec3 bitangent = acrossX * ux.y + acrossY * uy.y;
    float scale2 = max(dot(tangent, tangent), dot(bitangent, bitangent));
    if (scale2 <= 1e-24)
    {
        return normal;
    }
    float orientation = sign(dot(acrossX, px));
    vec3 detail = (tangent * slope.x + bitangent * slope.y) * (orientation * inversesqrt(scale2));
    float height = sqrt(max(0.01, 1.0 - slope2));
    return normalize(normal * mix(1.0, height, weight) + detail * weight);
}

void main()
{
    vec2 uv = retroUv(vUv, vAffineUv);
    vec4 data = texture(uBaseColorTexture, uv);
    vec3 base = uBaseColor.rgb * vColor.rgb * data.b;
    vec3 normal = normalize(vNormal);
    vec3 shaded;
    if (uLightingMode == kLightingPerVertex)
    {
        shaded = base * interpolatedIrradiance(normal);
    }
    else
    {
        normal = reliefNormal(normal, uv, 2.0 * data.rg - 1.0);
        // Bound the narrowest lobe for stable moving point lights. Alpha is data, never coverage.
        float roughness = max(data.a, 0.30);
        float alpha = roughness * roughness;
        shaded = shadedSurface(base, vWorldPosition, normal, alpha * alpha);
    }
    outColor = vec4(applyFog(tonemap(shaded / kPi), vWorldPosition), 1.0);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
