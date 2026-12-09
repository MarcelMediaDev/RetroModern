// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Sky.cpp
//  Description: Single-scattering atmosphere (Rayleigh, Mie, ozone) evaluated on the CPU for sky lighting. Mirrors
//               Shaders/Common/Atmosphere.glsl; constants and formulas must be changed in both.
// =====================================================================================================================

#include "Engine/Renderer/Sky.h"

#include <glm/exponential.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

namespace rm
{

namespace
{

// Earth-like atmosphere, distances in metres.
constexpr float kPlanetRadius = 6371e3f;
constexpr float kAtmosphereRadius = 6471e3f;
constexpr float kObserverAltitude = 1.0f;
constexpr glm::vec3 kRayleighScattering{5.802e-6f, 13.558e-6f, 33.1e-6f};
constexpr float kRayleighScaleHeight = 8000.0f;
constexpr float kMieScattering = 3.996e-6f;
constexpr float kMieExtinction = 4.440e-6f;
constexpr float kMieScaleHeight = 1200.0f;
constexpr float kMieAnisotropy = 0.8f;
constexpr glm::vec3 kOzoneAbsorption{0.650e-6f, 1.881e-6f, 0.085e-6f};
constexpr float kOzoneCenterAltitude = 25000.0f;
constexpr float kOzoneHalfWidth = 15000.0f;
constexpr int kViewSamples = 16;
constexpr int kLightSamples = 8;

// Hemisphere integration for the ambient colour.
constexpr int kElevationSteps = 8;
constexpr int kAzimuthSteps = 16;

// Densities relative to sea level: x = Rayleigh, y = Mie, z = ozone.
glm::vec3 densityAt(float radius)
{
    const float altitude = std::max(radius - kPlanetRadius, 0.0f);
    return {std::exp(-altitude / kRayleighScaleHeight), std::exp(-altitude / kMieScaleHeight),
            std::max(0.0f, 1.0f - std::abs(altitude - kOzoneCenterAltitude) / kOzoneHalfWidth)};
}

glm::vec3 extinction(const glm::vec3& opticalDepth, float haze)
{
    return kRayleighScattering * opticalDepth.x + glm::vec3(kMieExtinction * haze * opticalDepth.y) +
           kOzoneAbsorption * opticalDepth.z;
}

// Ray from radius `r` with direction cosine `mu` (relative to straight up). Written to avoid cancellation with
// planet-sized numbers in single precision.
bool hitsGround(float r, float mu)
{
    return mu < 0.0f && r * r * mu * mu - (r - kPlanetRadius) * (r + kPlanetRadius) >= 0.0f;
}

float distanceToTop(float r, float mu)
{
    const float k = (kAtmosphereRadius - r) * (kAtmosphereRadius + r);
    const float s = std::sqrt(std::max(r * r * mu * mu + k, 0.0f));
    return mu > 0.0f ? k / (r * mu + s) : s - r * mu;
}

float distanceToGround(float r, float mu)
{
    const float k = (r - kPlanetRadius) * (r + kPlanetRadius);
    const float s = std::sqrt(std::max(r * r * mu * mu - k, 0.0f));
    return k / std::max(s - r * mu, 1e-3f);
}

// Radius and direction cosines at distance `t` along a ray from (r, mu); `nu` is the cosine to the sun.
struct RayPoint
{
    float radius;
    float sunCosine;
};

RayPoint pointAlongRay(float r, float mu, float sunMu, float nu, float t)
{
    const float radius = std::sqrt(std::max(r * r + t * (t + 2.0f * r * mu), kPlanetRadius * kPlanetRadius));
    return {radius, std::clamp((r * sunMu + t * nu) / radius, -1.0f, 1.0f)};
}

glm::vec3 opticalDepthToTop(float r, float mu)
{
    const float step = distanceToTop(r, mu) / static_cast<float>(kLightSamples);
    glm::vec3 depth{0.0f};
    for (int index = 0; index < kLightSamples; ++index)
    {
        const float t = (static_cast<float>(index) + 0.5f) * step;
        depth += densityAt(std::sqrt(r * r + t * (t + 2.0f * r * mu))) * step;
    }
    return depth;
}

float rayleighPhase(float nu)
{
    return 3.0f / (16.0f * glm::pi<float>()) * (1.0f + nu * nu);
}

float miePhase(float nu)
{
    const float g = kMieAnisotropy;
    const float g2 = g * g;
    return 3.0f / (8.0f * glm::pi<float>()) * ((1.0f - g2) * (1.0f + nu * nu)) /
           ((2.0f + g2) * std::pow(1.0f + g2 - 2.0f * g * nu, 1.5f));
}

// In-scattered sunlight seen from the observer along `direction` (above the horizon only; the ambient integral
// never looks down).
glm::vec3 skyRadiance(const glm::vec3& direction, const glm::vec3& sunDirection, float intensity, float haze)
{
    const float r = kPlanetRadius + kObserverAltitude;
    const float mu = direction.y;
    const float sunMu = sunDirection.y;
    const float nu = glm::dot(direction, sunDirection);
    const float length = hitsGround(r, mu) ? distanceToGround(r, mu) : distanceToTop(r, mu);
    const float step = length / static_cast<float>(kViewSamples);

    glm::vec3 viewDepth{0.0f};
    glm::vec3 rayleigh{0.0f};
    glm::vec3 mie{0.0f};
    for (int index = 0; index < kViewSamples; ++index)
    {
        const float t = (static_cast<float>(index) + 0.5f) * step;
        const RayPoint point = pointAlongRay(r, mu, sunMu, nu, t);
        const glm::vec3 density = densityAt(point.radius);
        viewDepth += density * (0.5f * step);
        if (!hitsGround(point.radius, point.sunCosine))
        {
            const glm::vec3 transmittance =
                glm::exp(-extinction(viewDepth + opticalDepthToTop(point.radius, point.sunCosine), haze));
            rayleigh += transmittance * (density.x * step);
            mie += transmittance * (density.y * step);
        }
        viewDepth += density * (0.5f * step);
    }
    return intensity *
           (kRayleighScattering * rayleigh * rayleighPhase(nu) + kMieScattering * haze * mie * miePhase(nu));
}

} // namespace

bool isValid(const SkySettings& sky)
{
    return glm::dot(sky.sunDirection, sky.sunDirection) > 0.0f && sky.sunIntensity >= 0.0f && sky.haze >= 0.0f &&
           sky.exposure > 0.0f;
}

SkyLighting evaluateSkyLighting(const SkySettings& sky)
{
    SkyLighting lighting;
    lighting.sunDirection = glm::normalize(sky.sunDirection);

    const float r = kPlanetRadius + kObserverAltitude;
    const float sunMu = lighting.sunDirection.y;
    if (!hitsGround(r, sunMu))
    {
        lighting.sunColor = sky.sunIntensity * glm::exp(-extinction(opticalDepthToTop(r, sunMu), sky.haze));
    }

    // Irradiance on an upward-facing surface: integral of radiance * cos(zenith angle) over the upper hemisphere.
    const float elevationStep = glm::half_pi<float>() / static_cast<float>(kElevationSteps);
    const float azimuthStep = glm::two_pi<float>() / static_cast<float>(kAzimuthSteps);
    for (int elevation = 0; elevation < kElevationSteps; ++elevation)
    {
        const float zenith = (static_cast<float>(elevation) + 0.5f) * elevationStep;
        const float weight = std::cos(zenith) * std::sin(zenith) * elevationStep * azimuthStep;
        for (int azimuth = 0; azimuth < kAzimuthSteps; ++azimuth)
        {
            const float angle = (static_cast<float>(azimuth) + 0.5f) * azimuthStep;
            const glm::vec3 direction{std::sin(zenith) * std::cos(angle), std::cos(zenith),
                                      std::sin(zenith) * std::sin(angle)};
            lighting.ambientColor += skyRadiance(direction, lighting.sunDirection, sky.sunIntensity, sky.haze) * weight;
        }
    }
    return lighting;
}

} // namespace rm
