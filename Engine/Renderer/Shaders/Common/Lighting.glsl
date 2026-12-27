// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Lighting.glsl
//  Description: Lambert and rough dielectric lighting with sun, sky light from above, light bounced off a
//               grey ground from below, and the frame's directional, point and spot lights. surfaceLight() works in
//               the vertex stage (per-vertex lighting) and the fragment stage (per-pixel lighting); shadows are
//               applied per pixel by shadowedIrradiance().
// =====================================================================================================================

#include "Common/Frame.glsl"
#include "Common/Lights.glsl"
#include "Common/Shadows.glsl"

// Matches the ground colour seen below the horizon in Environment/Sky.frag.
const vec3 kGroundAlbedo = vec3(0.3);

// Light arriving at a surface, split by what can block it. Linear and already exposed.
struct SurfaceLight
{
    vec3 unshadowed;                   // sky light, ground bounce and lights without shadows
    vec3 sun;                          // the sun, before its shadow
    vec3 spots[kMaxShadowedSpotLights]; // each shadow-casting spot light, before its shadow
};

vec3 ambientIrradiance(vec3 normal)
{
    vec3 skyLight = uAmbientColor.rgb;
    vec3 groundLight = kGroundAlbedo * (uSunColor.rgb * max(uSunDirection.y, 0.0) + uAmbientColor.rgb);
    return mix(groundLight, skyLight, 0.5 + 0.5 * normal.y);
}

// Inverse-square falloff, smoothly reaching zero at `range`.
float distanceAttenuation(float distance, float range)
{
    float ratio = distance / range;
    float window = clamp(1.0 - ratio * ratio * ratio * ratio, 0.0, 1.0);
    return window * window / max(distance * distance, 0.01);
}

vec3 lightIrradiance(LightData light, vec3 position, vec3 normal)
{
    int type = int(light.directionType.w);
    vec3 direction = light.directionType.xyz;
    if (type == kLightDirectional)
    {
        return light.color.rgb * max(dot(normal, -direction), 0.0);
    }

    vec3 offset = light.positionRange.xyz - position;
    float distance = length(offset);
    vec3 toLight = offset / max(distance, 1e-4);
    float attenuation = distanceAttenuation(distance, light.positionRange.w);
    if (type == kLightSpot)
    {
        attenuation *= smoothstep(light.spotCosines.x, light.spotCosines.y, dot(-toLight, direction));
    }
    return light.color.rgb * attenuation * max(dot(normal, toLight), 0.0);
}

// Light arriving at a surface at `position` facing `normal` (normalised), without shadows.
SurfaceLight surfaceLight(vec3 position, vec3 normal)
{
    SurfaceLight light;
    light.unshadowed = ambientIrradiance(normal);
    light.sun = uSunColor.rgb * max(dot(normal, uSunDirection.xyz), 0.0);
    for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
    {
        light.spots[layer] = vec3(0.0);
    }
    for (int index = 0; index < uLightCount; ++index)
    {
        vec3 irradiance = lightIrradiance(uLights[index], position, normal);
        int shadowLayer = int(uLights[index].spotCosines.z);
        if (shadowLayer >= 0)
        {
            light.spots[shadowLayer] += irradiance;
        }
        else
        {
            light.unshadowed += irradiance;
        }
    }
    return light;
}

// Fragment stage: total light after shadows. `light` may come from surfaceLight() at another point (the vertices).
vec3 shadowedIrradiance(SurfaceLight light, vec3 position, vec3 normal)
{
    vec3 irradiance = light.unshadowed + light.sun * sunShadow(position, normal);
    for (int layer = 0; layer < kMaxShadowedSpotLights; ++layer)
    {
        if (any(greaterThan(light.spots[layer], vec3(0.0))))
        {
            irradiance += light.spots[layer] * spotShadow(layer, position, normal);
        }
    }
    return irradiance;
}

// Opaque, rough dielectric response for the per-pixel path. Keep vertex-lit
// scenes on the original diffuse model. Light and shadow are evaluated once.
vec3 directSurface(vec3 base, vec3 n, vec3 v, vec3 l, float alpha2)
{
    float nl = max(dot(n, l), 0.0);
    float nv = max(dot(n, v), 0.001);
    vec3 h = (l + v) * inversesqrt(max(dot(l + v, l + v), 1e-6));
    float nh = clamp(dot(n, h), 0.0, 1.0);
    float d = nh * nh * (alpha2 - 1.0) + 1.0;
    float distribution = alpha2 / (d * d);
    float visibility = 0.5 / max(0.001, nl * sqrt(nv * nv * (1.0 - alpha2) + alpha2)
                                      + nv * sqrt(nl * nl * (1.0 - alpha2) + alpha2));
    float fresnel = 0.04 + 0.96 * pow(1.0 - clamp(dot(v, h), 0.0, 1.0), 5.0);
    return nl * (base * (1.0 - fresnel) + distribution * visibility * fresnel);
}

// The caller divides by pi, including the normalisation of the GGX lobe.
// alpha2 is squared GGX alpha, i.e. perceptual roughness raised to the fourth power.
vec3 shadedSurface(vec3 base, vec3 position, vec3 normal, float alpha2)
{
    vec3 eye = uCameraPosition.xyz - position;
    vec3 view = eye * inversesqrt(max(dot(eye, eye), 1e-6));
    float strength = clamp(uRetroColor.z, 0.0, 1.0);
    float nl = dot(normal, uSunDirection.xyz);
    float visibility = nl > 0.0 ? sunShadow(position, normal, strength) : 1.0;
    vec3 key = uSunColor.rgb;
    vec3 result = base * ambientIrradiance(normal);
    if (strength > 0.0)
    {
        // Use the horizon as a cue for the broad outdoor light. Leave authored local lights
        // independent so a lamp can still illuminate a surface in the sun's shadow.
        const vec3 luminance = vec3(0.2126, 0.7152, 0.0722);
        float dark = uFogRange.z * (1.0 - smoothstep(0.0, 0.28, dot(uFogColor.rgb, luminance)));
        float peak = max(max(uFogColor.r, uFogColor.g), max(uFogColor.b, 0.001));
        vec3 tint = mix(vec3(1.0), uFogColor.rgb / peak, 0.32 * dark);
        vec3 sky = uAmbientColor.rgb * tint;
        vec3 sunlight = uSunColor.rgb * tint * (1.0 - 0.57 * dark);
        key = mix(key, sunlight, strength);

        // A smaller fraction of the key light reaches soffits and other downward-facing surfaces.
        // Reuse the filtered shadow to reduce bounce near occluders without a second map lookup.
        float open = 1.0 - 0.32 * (1.0 - visibility) * smoothstep(0.0, 0.35, nl);
        vec3 ground = kGroundAlbedo * (sky + 0.25 * sunlight * max(uSunDirection.y, 0.0));
        vec3 indirect = mix(ground, sky, smoothstep(-1.0, 1.0, normal.y));

        // Tighten grazing reflections on dark, nearly level surfaces. Limit the lobe width
        // so a moving camera does not turn small point lights into single-pixel flashes.
        float nv = clamp(dot(normal, view), 0.0, 1.0);
        float grazing = (1.0 - smoothstep(0.05, 0.60, nv)) * smoothstep(0.82, 0.99, normal.y);
        float sheen = grazing * (1.0 - smoothstep(0.04, 0.32, dot(base, luminance)));
        alpha2 = mix(alpha2, 0.036, strength * sheen);
        vec3 ambient = base * indirect + sky * (0.085 * sheen * (1.0 - nv));
        result = mix(result, ambient * open, strength);
    }
    if (nl > 0.0)
    {
        result += key * directSurface(base, normal, view, uSunDirection.xyz, alpha2) * visibility;
    }
    for (int i = 0; i < uLightCount; ++i)
    {
        LightData light = uLights[i];
        vec3 direction = -light.directionType.xyz;
        float attenuation = 1.0;
        if (int(light.directionType.w) != kLightDirectional)
        {
            vec3 delta = light.positionRange.xyz - position;
            float dist = length(delta);
            if (dist >= light.positionRange.w || dot(normal, delta) <= 0.0)
                continue;
            direction = delta / max(dist, 0.0001);
            attenuation = distanceAttenuation(dist, light.positionRange.w);
            if (int(light.directionType.w) == kLightSpot)
            {
                attenuation *= smoothstep(light.spotCosines.x, light.spotCosines.y,
                                          dot(-direction, light.directionType.xyz));
                int layer = int(light.spotCosines.z);
                if (layer >= 0 && attenuation > 0.0)
                    attenuation *= spotShadow(layer, position, normal);
            }
        }
        result += light.color.rgb * attenuation * directSurface(base, normal, view, direction, alpha2);
    }
    return result;
}
