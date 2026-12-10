// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Fog.glsl
//  Description: Linear distance fog from the frame block: surfaces fade to the fog colour between its start and end
//               distance from the camera. Applied to final (tone-mapped) colours.
// =====================================================================================================================

#include "Common/Frame.glsl"

// 0 (no fog) to 1 (only fog colour) for a point `worldPosition`.
float fogAmount(vec3 worldPosition)
{
    if (uFogRange.z < 0.5)
    {
        return 0.0;
    }
    float distanceToCamera = length(worldPosition - uCameraPosition.xyz);
    return clamp((distanceToCamera - uFogRange.x) / (uFogRange.y - uFogRange.x), 0.0, 1.0);
}

vec3 applyFog(vec3 color, vec3 worldPosition)
{
    return mix(color, uFogColor.rgb, fogAmount(worldPosition));
}

vec3 applySkyFog(vec3 skyColor)
{
    return uFogRange.z < 0.5 ? skyColor : mix(skyColor, uFogColor.rgb, uFogColor.a);
}
