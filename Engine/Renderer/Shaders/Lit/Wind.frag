// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Wind.frag
//  Description: Wind surface pass.
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceFragment.glsl"

void main()
{
    vec4 albedo = uBaseColor * texture(uBaseColorTexture, retroUv(vUv, vAffineUv)) * vColor;
    outColor = standardSurface(albedo, normalize(vNormal));
#ifdef RM_RETRO_DEPTH
    gl_FragDepth = retroDepth(0.0);
#endif
}
