// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Post/RetroColor.frag
//  Description: Optionally grades the lit scene in linear space, then encodes it for display (sRGB) and reduces
//               it to the frame's colour depth with optional ordered dithering.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/RetroColor.glsl"

layout(binding = RM_TEX_SCENE_COLOR) uniform sampler2D uSceneColor;

out vec4 outColor;

#include "Common/Lights.glsl"
layout(binding = RM_TEX_SCENE_DEPTH) uniform sampler2D uSceneDepth;

// Perspective projection uses reversed zero-to-one depth.
float viewDepth(ivec2 pixel)
{
    float depth = texelFetch(uSceneDepth, clamp(pixel, ivec2(0), ivec2(uInternalSize.xy) - 1), 0).r;
    return uProjection[3][2] / max(depth + uProjection[2][2], 1e-7);
}

// Compare symmetric depth samples. A flat slope cancels; suppress large steps at silhouettes.
float contactShade(ivec2 pixel, float depth)
{
    const vec2 axes[4] = vec2[](vec2(1,0), vec2(0,1), vec2(0.707,0.707), vec2(0.707,-0.707));
    float radius = clamp(0.16 * uProjection[1][1] * uInternalSize.y / depth, 1.5, 12.0);
    float occlusion = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        ivec2 offset = ivec2(round(axes[i] * radius));
        vec2 gap = depth - vec2(viewDepth(pixel + offset), viewDepth(pixel - offset));
        float weight = 1.0 - smoothstep(0.42, 1.6, max(abs(gap.x), abs(gap.y)));
        occlusion += weight * smoothstep(0.018, 0.4, gap.x + gap.y);
    }
    // A minimum-size tap eventually spans whole windows on distant facades.
    return 1.0 - occlusion * 0.091 * (1.0 - smoothstep(12.0, 42.0, depth));
}

// Approximate scattering over the visible part of a camera ray through each point-light volume.
vec3 litMist(vec3 ray, float distanceToSurface)
{
    vec3 halo = vec3(0.0);
    for (int i = 0; i < uLightCount; ++i)
    {
        LightData lamp = uLights[i];
        if (int(lamp.directionType.w) != kLightPoint)
            continue;
        vec3 delta = lamp.positionRange.xyz - uCameraPosition.xyz;
        float t = dot(delta, ray);
        float radius = min(lamp.positionRange.w, 6.0);
        if (radius <= 0.0 || t <= 0.0 || t - radius > distanceToSurface)
            continue;
        vec3 radial = delta - ray * t;
        float r2 = dot(radial, radial);
        if (r2 > radius * radius)
            continue;
        // Ramp at the camera and at the opaque surface. This also keeps an off-screen
        // bulb from flashing across the frame when it passes behind the camera.
        float visible = smoothstep(0.0, 0.45 * radius, t)
                      * smoothstep(-sqrt(r2 + 0.16), 0.0, distanceToSurface - t);
        float falloff = 1.0 - r2 / (radius * radius);
        halo += lamp.color.rgb * (0.00049 * visible * falloff * falloff / (0.29 + r2));
    }
    // Keep overlapping light volumes from bleaching the background.
    return halo / (1.0 + 2.6 * max(halo.r, max(halo.g, halo.b)));
}

const vec3 kLuminance = vec3(0.2126, 0.7152, 0.0722);

vec3 bloom(vec2 uv, float level, float threshold)
{
    vec2 offset = exp2(level) * 0.44 / uInternalSize.xy;
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 4; ++i)
    {
        vec2 signXY = vec2((i & 1) == 0 ? -1 : 1, i < 2 ? -1 : 1);
        vec3 c = textureLod(uSceneColor, uv + offset * signXY, level).rgb;
        // The input is already tone mapped. Use a soft knee and retain saturated
        // light sources without smearing lettering or mid-tone surface detail.
        float intensity = mix(dot(c, kLuminance), max(c.r, max(c.g, c.b)), 0.32);
        sum += c * smoothstep(threshold, threshold + 0.30, intensity);
    }
    return sum * 0.25;
}

// The material pass has already applied the scene's distance fog. Add a soft
// horizon component in the same distance range, leaving nearby subjects clear.
vec3 aerialPerspective(vec3 color, float distanceToSurface, float elevation)
{
    if (uFogRange.z < 0.5)
        return color;
    float span = max(uFogRange.y - uFogRange.x, 0.001);
    float path = max(distanceToSurface - 0.5 * uFogRange.x, 0.0) / span;
    float horizon = 1.0 / (1.0 + 24.0 * elevation * elevation);
    float air = (1.0 - exp2(-2.1 * path)) * (0.09 + 0.23 * horizon);
    return mix(color, uFogColor.rgb * (1.0 + 0.64 * horizon), air);
}

vec3 filmResponse(vec3 light)
{
    // A luminance-dependent toe opens dark fabric and masonry without raising
    // the black point. Separate cool shadows from warmer highlights gently.
    float luminance = dot(light, kLuminance);
    float shadow = 1.0 - smoothstep(0.0, 0.15, luminance);
    vec3 balanced = light * mix(vec3(1.038, 1.0, 0.968), vec3(0.961, 1.012, 1.036), shadow);
    balanced *= 1.09 + 0.16 / (1.0 + 72.0 * luminance);

    // The shoulder is continuous in value and slope at the knee. Retain
    // some of the original channel ratios in coloured lamps and reflections.
    const float knee = 0.49;
    vec3 excess = max(balanced - knee, 0.0);
    vec3 rolled = min(balanced, knee) + excess / (1.0 + excess / (1.0 - knee));
    float peak = max(balanced.r, max(balanced.g, balanced.b));
    float compressed = max(rolled.r, max(rolled.g, rolled.b));
    return mix(rolled, balanced * (compressed / max(peak, 1e-6)), 0.24);
}

// The opaque water pass stores its wave slope in the lower half of the scene alpha channel.
// Trace a reflected ray against visible geometry. Missing hits keep the analytic water colour.
vec3 riverReflection(vec3 eye, vec3 ray, float slope, vec3 water)
{
    vec3 direction = mat3(uView) * reflect(ray, normalize(vec3(slope * 0.28, 1.0, slope)));
    // Cover distant banks at grazing angles without increasing the sample count.
    // Keep fine steps near the surface for kerbs, low walls and moorings.
    float reach = 4.0 * smoothstep(14.0, 60.0, -eye.z);
    float previous = 0.0;
    for (int i = 1; i <= 26; ++i)
    {
        float t = float(i) * (0.065 + 0.105 * float(i));
        t *= 1.0 + reach * (float(i) / 26.0);
        vec3 p = eye + t * direction;
        if (p.z >= -0.001)
            break;
        vec2 hit = 0.5 - 0.5 * vec2(uProjection[0][0], uProjection[1][1]) * p.xy / p.z;
        if (any(lessThanEqual(hit, vec2(0.0))) || any(greaterThanEqual(hit, vec2(1.0))))
            break;
        ivec2 samplePixel = ivec2(hit * uInternalSize.xy);
        float gap = -p.z - viewDepth(samplePixel);
        if (gap >= 0.0 && texelFetch(uSceneColor, samplePixel, 0).a > 0.75)
        {
            if (gap > t - previous + 1.75)
                break;
            float lo = previous;
            float hi = t;
            for (int j = 0; j < 4; ++j)
            {
                float mid = 0.5 * (lo + hi);
                vec3 q = eye + mid * direction;
                vec2 coord = 0.5 - 0.5 * vec2(uProjection[0][0], uProjection[1][1]) * q.xy / q.z;
                if (-q.z < viewDepth(ivec2(coord * uInternalSize.xy)))
                    lo = mid;
                else
                {
                    hit = coord;
                    hi = mid;
                }
            }
            vec2 border = min(hit, 1.0 - hit);
            float fade = smoothstep(0.0, 0.075, min(border.x, border.y));
            vec3 reflection = textureLod(uSceneColor, hit, 1.6 + abs(slope) * 6.0).rgb;
            float grazing = pow(max(1.0 - abs(ray.y), 0.0), 2.0);
            return water + reflection * vec3(0.62, 0.68, 0.81) * fade * grazing;
        }
        previous = t;
    }
    return water;
}

// An opaque puddle hides the paving beneath it. Recover a little of that colour
// from the dry side of the contact, without softening reflections in open water.
vec3 softenWaterEdge(ivec2 pixel, vec3 eye, vec3 water)
{
    const ivec2 taps[8] = ivec2[](ivec2(-1,-1), ivec2(1,-1), ivec2(-1,1), ivec2(1,1),
                                  ivec2(-2,0), ivec2(2,0), ivec2(0,-2), ivec2(0,2));
    vec3 up = uView[1].xyz;
    vec2 scale = 2.0 / (uInternalSize.xy * vec2(uProjection[0][0], uProjection[1][1]));
    vec4 shore = vec4(0.0);
    for (int i = 0; i < 8; ++i)
    {
        ivec2 p = clamp(pixel + taps[i], ivec2(0), ivec2(uInternalSize.xy) - 1);
        vec4 sampleColor = texelFetch(uSceneColor, p, 0);
        if (sampleColor.a <= 0.75)
            continue;
        // Compare world heights, since even adjacent pixels can be far apart
        // in depth on a receding road. Reject kerbs and foreground silhouettes.
        vec3 other = vec3((vec2(p) + 0.5 - 0.5 * uInternalSize.xy) * scale, -1.0) * viewDepth(p);
        float weight = (i < 4 ? 0.19 : 0.11) * (1.0 - smoothstep(0.012, 0.045, abs(dot(other - eye, up))));
        shore += vec4(sampleColor.rgb, 1.0) * weight;
    }
    return mix(water, shore.rgb / max(shore.a, 0.001), min(shore.a, 0.72));
}

vec3 cinematic(vec3 color, ivec2 pixel)
{
    vec2 uv = gl_FragCoord.xy / uInternalSize.xy;
    vec2 screen = uv * 2.0 - 1.0;
    vec3 eyeRay = vec3(screen / vec2(uProjection[0][0], uProjection[1][1]), -1.0);
    vec3 ray = normalize(transpose(mat3(uView)) * eyeRay);
    float depth = viewDepth(pixel);
    float distanceToSurface = length(eyeRay) * depth;
    float level = max(0.0, log2(uInternalSize.y / 270.0));
    // Successively coarser mip levels dilute individual bulbs. Lower the
    // extraction threshold as the radius grows, with less energy in the tail.
    vec3 glow = 0.24 * bloom(uv, level, 0.17)
              + 0.17 * bloom(uv, level + 1.65, 0.11)
              + 0.11 * bloom(uv, level + 3.25, 0.065);
    float mask = texelFetch(uSceneColor, pixel, 0).a;
    if (mask < 0.5 && mask > 0.0)
    {
        vec3 eye = eyeRay * depth;
        color = riverReflection(eye, ray, (mask - 0.25) * 0.25, color);
        color = softenWaterEdge(pixel, eye, color);
    }
    vec3 base = aerialPerspective(color * contactShade(pixel, depth), distanceToSurface, ray.y);
    vec3 light = base + glow + litMist(ray, distanceToSurface);
    if (uRetroColor.w > 0.0)
    {
        // Seven overlapping samples from the existing linear scene pyramid. Preserve bright practicals.
        float radius = uRetroColor.w * 0.047 * uInternalSize.y;
        float lod = max(log2(max(1.0, radius * 0.75)), 0.0);
        vec3 sum = textureLod(uSceneColor, uv, lod).rgb;
        float weight = 1.0;
        for (int i = 0; i < 6; ++i)
        {
            float angle = float(i) * 1.04719755;
            vec2 delta = vec2(cos(angle), sin(angle)) * radius / uInternalSize.xy;
            vec3 tap = textureLod(uSceneColor, uv + delta, lod).rgb;
            float w = 1.0 + 4.0 * max(tap.r, max(tap.g, tap.b));
            sum += tap * w;
            weight += w;
        }
        light = mix(light, sum / weight, smoothstep(0.0, 1.5, radius));
    }
    light *= 1.0 - 0.215 * smoothstep(0.32, 2.0, dot(screen, screen));
    return filmResponse(max(light, vec3(0.0)));
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec3 color = texelFetch(uSceneColor, pixel, 0).rgb;
    if (uRetroColor.z > 0.0)
        color = mix(color, cinematic(color, pixel), min(uRetroColor.z, 1.0));
    if (uInternalSize.w > 0.0)
        color = mix(color, vec3(dot(color, kLuminance)), min(uInternalSize.w, 1.0));
    color = linearToSrgb(color);
    if (uRetroColor.x > 0.0)
    {
        float threshold = uRetroColor.y > 0.5 ? bayerThreshold(uvec2(pixel)) : 0.5;
        color = quantizeColor(color, uRetroColor.x, threshold);
    }
    outColor = vec4(color, 1.0);
}
