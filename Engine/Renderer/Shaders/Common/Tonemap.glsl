// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Tonemap.glsl
//  Description: Compresses linear colours brighter than about 0.8 into the displayable range and leaves darker
//               colours almost unchanged (Khronos PBR Neutral tone mapper). Input is already exposed; output stays
//               linear.
// =====================================================================================================================

vec3 tonemap(vec3 color)
{
    const float kStartCompression = 0.8 - 0.04;
    const float kDesaturation = 0.15;

    float darkest = min(color.r, min(color.g, color.b));
    float offset = darkest < 0.08 ? darkest - 6.25 * darkest * darkest : 0.04;
    color -= offset;

    float peak = max(color.r, max(color.g, color.b));
    if (peak < kStartCompression)
    {
        return color;
    }
    const float d = 1.0 - kStartCompression;
    float newPeak = 1.0 - d * d / (peak + d - kStartCompression);
    color *= newPeak / peak;
    float desaturate = 1.0 - 1.0 / (kDesaturation * (peak - newPeak) + 1.0);
    return mix(color, vec3(newPeak), desaturate);
}
