// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.frag
//  Description: Standard lit surface: material colour (base colour x base-colour texture x vertex colour) times the
//               diffuse light from Common/Lighting.glsl, per pixel or interpolated from the vertices, with shadows
//               applied per pixel, tone mapped and fogged. The RM_RETRO_DEPTH variant rounds its depth.
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceFragment.glsl"

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, retroUv(vUv, vAffineUv)) * vColor;
    outColor = standardSurface(albedo, normalize(vNormal));
    outColor.rgb = maskedGround(outColor.rgb, vWorldPosition);
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
