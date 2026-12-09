// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Atmosphere.glsl
//  Description: Single-scattering atmosphere (Rayleigh, Mie, ozone) seen from 1 m above an Earth-sized planet.
//               Mirrors Engine/Renderer/Sky.cpp; constants and formulas must be changed in both.
// =====================================================================================================================

const float kPi = 3.14159265;

const float kPlanetRadius = 6371e3;
const float kAtmosphereRadius = 6471e3;
const float kObserverAltitude = 1.0;
const vec3 kRayleighScattering = vec3(5.802e-6, 13.558e-6, 33.1e-6);
const float kRayleighScaleHeight = 8000.0;
const float kMieScattering = 3.996e-6;
const float kMieExtinction = 4.440e-6;
const float kMieScaleHeight = 1200.0;
const float kMieAnisotropy = 0.8;
const vec3 kOzoneAbsorption = vec3(0.650e-6, 1.881e-6, 0.085e-6);
const float kOzoneCenterAltitude = 25000.0;
const float kOzoneHalfWidth = 15000.0;
const int kViewSamples = 16;
const int kLightSamples = 8;

// Densities relative to sea level: x = Rayleigh, y = Mie, z = ozone.
vec3 densityAt(float radius)
{
    float altitude = max(radius - kPlanetRadius, 0.0);
    return vec3(exp(-altitude / kRayleighScaleHeight), exp(-altitude / kMieScaleHeight),
                max(0.0, 1.0 - abs(altitude - kOzoneCenterAltitude) / kOzoneHalfWidth));
}

vec3 extinction(vec3 opticalDepth, float haze)
{
    return kRayleighScattering * opticalDepth.x + vec3(kMieExtinction * haze * opticalDepth.y) +
           kOzoneAbsorption * opticalDepth.z;
}

// Ray from radius `r` with direction cosine `mu` (relative to straight up). Written to avoid cancellation with
// planet-sized numbers in single precision.
bool hitsGround(float r, float mu)
{
    return mu < 0.0 && r * r * mu * mu - (r - kPlanetRadius) * (r + kPlanetRadius) >= 0.0;
}

float distanceToTop(float r, float mu)
{
    float k = (kAtmosphereRadius - r) * (kAtmosphereRadius + r);
    float s = sqrt(max(r * r * mu * mu + k, 0.0));
    return mu > 0.0 ? k / (r * mu + s) : s - r * mu;
}

float distanceToGround(float r, float mu)
{
    float k = (r - kPlanetRadius) * (r + kPlanetRadius);
    float s = sqrt(max(r * r * mu * mu - k, 0.0));
    return k / max(s - r * mu, 1e-3);
}

vec3 opticalDepthToTop(float r, float mu)
{
    float stepLength = distanceToTop(r, mu) / float(kLightSamples);
    vec3 depth = vec3(0.0);
    for (int index = 0; index < kLightSamples; ++index)
    {
        float t = (float(index) + 0.5) * stepLength;
        depth += densityAt(sqrt(r * r + t * (t + 2.0 * r * mu))) * stepLength;
    }
    return depth;
}

float rayleighPhase(float nu)
{
    return 3.0 / (16.0 * kPi) * (1.0 + nu * nu);
}

float miePhase(float nu)
{
    float g = kMieAnisotropy;
    float g2 = g * g;
    return 3.0 / (8.0 * kPi) * ((1.0 - g2) * (1.0 + nu * nu)) / ((2.0 + g2) * pow(1.0 + g2 - 2.0 * g * nu, 1.5));
}

struct SkySample
{
    vec3 radiance;      // in-scattered sunlight along the view ray
    vec3 transmittance; // of the whole view ray (to the top of the atmosphere or the ground)
    bool hitsGround;
    float groundSunCosine; // sun cosine at the ground point, when the ray hits the ground
};

SkySample skyAlongRay(vec3 direction, vec3 sunDirection, float intensity, float haze)
{
    float r = kPlanetRadius + kObserverAltitude;
    float mu = direction.y;
    float sunMu = sunDirection.y;
    float nu = dot(direction, sunDirection);
    bool ground = hitsGround(r, mu);
    float rayLength = ground ? distanceToGround(r, mu) : distanceToTop(r, mu);
    float stepLength = rayLength / float(kViewSamples);

    vec3 viewDepth = vec3(0.0);
    vec3 rayleigh = vec3(0.0);
    vec3 mie = vec3(0.0);
    for (int index = 0; index < kViewSamples; ++index)
    {
        float t = (float(index) + 0.5) * stepLength;
        float radius = sqrt(max(r * r + t * (t + 2.0 * r * mu), kPlanetRadius * kPlanetRadius));
        float pointSunMu = clamp((r * sunMu + t * nu) / radius, -1.0, 1.0);
        vec3 density = densityAt(radius);
        viewDepth += density * (0.5 * stepLength);
        if (!hitsGround(radius, pointSunMu))
        {
            vec3 transmittance = exp(-extinction(viewDepth + opticalDepthToTop(radius, pointSunMu), haze));
            rayleigh += transmittance * (density.x * stepLength);
            mie += transmittance * (density.y * stepLength);
        }
        viewDepth += density * (0.5 * stepLength);
    }

    SkySample result;
    result.radiance =
        intensity * (kRayleighScattering * rayleigh * rayleighPhase(nu) + kMieScattering * haze * mie * miePhase(nu));
    result.transmittance = exp(-extinction(viewDepth, haze));
    result.hitsGround = ground;
    result.groundSunCosine = clamp((r * sunMu + rayLength * nu) / kPlanetRadius, -1.0, 1.0);
    return result;
}
