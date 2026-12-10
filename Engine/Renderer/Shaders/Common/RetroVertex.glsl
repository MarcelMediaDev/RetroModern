// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/RetroVertex.glsl
//  Description: Vertex-stage retro effects for surface shaders: view-space precision (rounding positions relative
//               to the camera) and snapping screen positions to the internal pixel grid, plus the affine texture
//               mapping amount. Requires Common/Frame.glsl.
// =====================================================================================================================

#include "Common/Frame.glsl"

// Clip-space position of `worldPosition` with the frame's vertex precision and snapping applied.
vec4 retroClipPosition(vec4 worldPosition)
{
    vec4 viewPosition = uView * worldPosition;
    float precisionStep = uRetroVertex.y;
    if (precisionStep > 0.0)
    {
        viewPosition.xyz = round(viewPosition.xyz / precisionStep) * precisionStep;
    }
    vec4 clipPosition = uProjection * viewPosition;

    float snapPixels = uRetroVertex.x;
    // Vertices behind the camera are clipped anyway; dividing by their w would flip them.
    if (snapPixels > 0.0 && clipPosition.w > 0.0)
    {
        vec2 pixel = (clipPosition.xy / clipPosition.w * 0.5 + 0.5) * uInternalSize.xy;
        pixel = round(pixel / snapPixels) * snapPixels;
        clipPosition.xy = (pixel / uInternalSize.xy * 2.0 - 1.0) * clipPosition.w;
    }
    return clipPosition;
}

// Texture coordinate for the fragment stage: blends the perspective-correct and the affine (noperspective)
// interpolation of the same vertex UV.
vec2 retroUv(vec2 perspectiveUv, vec2 affineUv)
{
    return mix(perspectiveUv, affineUv, uRetroVertex.z);
}
