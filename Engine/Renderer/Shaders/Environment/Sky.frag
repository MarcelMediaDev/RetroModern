// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Environment/Sky.frag
//  Description: Procedural sky: atmospheric scattering per pixel, a sun disc above the horizon and sunlit ground
//               seen through the air below it, exposed, tone mapped and covered by the fog's sky amount.
// =====================================================================================================================

#version 450 core

#include "Common/Frame.glsl"
#include "Common/Sky.glsl"
#include "Common/Atmosphere.glsl"
#include "Common/Tonemap.glsl"
#include "Common/Fog.glsl"

in vec3 vDirection;

layout(location = 0) out vec4 outColor;

// About twice the real sun, so the disc stays visible at low internal resolutions.
const float kSunAngularRadius = 0.0087;
const float kSunDiscRadiance = 2000.0;
const vec3 kGroundAlbedo = vec3(0.3);

void main()
{
    vec3 direction = normalize(vDirection);
    vec3 sunDirection = uSunDirection.xyz;
    SkySample sky = skyAlongRay(direction, sunDirection, uSkySunIntensity, uSkyHaze);
    vec3 radiance = sky.radiance;

    if (sky.hitsGround)
    {
        float groundRadius = kPlanetRadius;
        if (!hitsGround(groundRadius, sky.groundSunCosine))
        {
            vec3 sunlight =
                uSkySunIntensity * exp(-extinction(opticalDepthToTop(groundRadius, sky.groundSunCosine), uSkyHaze));
            radiance += sky.transmittance * kGroundAlbedo / kPi * sunlight * max(sky.groundSunCosine, 0.0);
        }
    }
    else
    {
        float disc = smoothstep(cos(kSunAngularRadius * 1.2), cos(kSunAngularRadius), dot(direction, sunDirection));
        radiance += uSkySunIntensity * kSunDiscRadiance * disc * sky.transmittance;
    }

    outColor = vec4(applySkyFog(tonemap(radiance * uSkyExposure)), 1.0);
}
