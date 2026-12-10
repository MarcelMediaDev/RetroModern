// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Environment/Grid.frag
//  Description: Anti-aliased minor and major grid lines about one pixel wide, computed per pixel from the world
//               position. Lines fade where they would shimmer (closer than a few pixels) and towards the fade
//               distance. Output is fogged and blended over the scene; the RM_RETRO_DEPTH variant rounds its depth.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/Grid.glsl"
#include "Common/Fog.glsl"
#include "Common/RetroDepth.glsl"

in vec3 vWorldPosition;

layout(location = 0) out vec4 outColor;

const float kGridDepthPull = 1e-4; // fraction of the distance

// Coverage (0..1) of lines `spacing` metres apart.
float lineCoverage(vec2 position, float spacing)
{
    vec2 coord = position / spacing;
    vec2 pixelSize = max(fwidth(coord), vec2(1e-6));
    vec2 distanceToLine = abs(fract(coord - 0.5) - 0.5) / pixelSize;
    float line = 1.0 - min(min(distanceToLine.x, distanceToLine.y), 1.0);
    float density = max(pixelSize.x, pixelSize.y);
    return line * (1.0 - smoothstep(0.15, 0.35, density));
}

void main()
{
    vec2 position = vWorldPosition.xz;
    vec4 minor = vec4(uGridMinorColor.rgb, uGridMinorColor.a * lineCoverage(position, uGridCellSize));
    vec4 major = vec4(uGridMajorColor.rgb, uGridMajorColor.a * lineCoverage(position, uGridCellSize * uGridMajorEvery));
    vec4 color = mix(minor, major, step(minor.a, major.a));

    float distanceToCamera = length(position - uCameraPosition.xz);
    color.a *= 1.0 - smoothstep(0.5 * uGridFadeDistance, uGridFadeDistance, distanceToCamera);
    outColor = vec4(applyFog(color.rgb, vWorldPosition), color.a);
#ifdef RM_RETRO_DEPTH
    // A floor at Y = 0 rounds to the same depth; stay just in front of it, as the polygon offset does otherwise.
    gl_FragDepth = retroDepth(kGridDepthPull);
#endif
}
