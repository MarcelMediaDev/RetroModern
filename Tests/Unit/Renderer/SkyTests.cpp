// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/SkyTests.cpp
//  Description: Unit tests for the CPU sky evaluation: sunlight colour by sun height, the sun below the horizon,
//               the colour of sky light, haze and intensity scaling, and settings validation.
// =====================================================================================================================

#include "Engine/Renderer/Sky.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <cmath>

namespace
{

rm::SkySettings sunAtElevation(float degrees)
{
    const float radians = degrees * 3.14159265f / 180.0f;
    return rm::SkySettings{.sunDirection = {std::cos(radians), std::sin(radians), 0.0f}};
}

} // namespace

TEST_CASE("Sky lighting normalises the sun direction", "[renderer][sky]")
{
    const rm::SkyLighting lighting = rm::evaluateSkyLighting(rm::SkySettings{.sunDirection = {0.0f, 5.0f, 0.0f}});
    CHECK(glm::length(lighting.sunDirection) == Catch::Approx(1.0f));
    CHECK(lighting.sunDirection.y == Catch::Approx(1.0f));
}

TEST_CASE("A high sun is bright and nearly white, a low sun is dimmer and red", "[renderer][sky]")
{
    const rm::SkySettings settings = sunAtElevation(60.0f);
    const rm::SkyLighting noon = rm::evaluateSkyLighting(settings);
    const rm::SkyLighting sunset = rm::evaluateSkyLighting(sunAtElevation(2.0f));

    // Air absorbs some light even straight up, blue most of all.
    CHECK(noon.sunColor.r < settings.sunIntensity);
    CHECK(noon.sunColor.r > 0.8f * settings.sunIntensity);
    CHECK(noon.sunColor.b > 0.5f * settings.sunIntensity);
    CHECK(noon.sunColor.r > noon.sunColor.b);

    CHECK(sunset.sunColor.r < noon.sunColor.r);
    CHECK(sunset.sunColor.r > 0.0f);
    CHECK(sunset.sunColor.r / sunset.sunColor.b > 4.0f * (noon.sunColor.r / noon.sunColor.b));
}

TEST_CASE("A sun below the horizon gives no direct light and little sky light", "[renderer][sky]")
{
    const rm::SkyLighting night = rm::evaluateSkyLighting(sunAtElevation(-20.0f));
    const rm::SkyLighting day = rm::evaluateSkyLighting(sunAtElevation(45.0f));
    CHECK(night.sunColor == glm::vec3(0.0f));
    CHECK(night.ambientColor.b < 0.01f * day.ambientColor.b);
}

TEST_CASE("Daytime sky light is blue and weaker than the sun", "[renderer][sky]")
{
    const rm::SkyLighting day = rm::evaluateSkyLighting(sunAtElevation(45.0f));
    CHECK(day.ambientColor.b > day.ambientColor.g);
    CHECK(day.ambientColor.g > day.ambientColor.r);
    CHECK(day.ambientColor.r > 0.0f);
    CHECK(day.ambientColor.b < day.sunColor.b);
}

TEST_CASE("Haze dims the sun and intensity scales all light", "[renderer][sky]")
{
    rm::SkySettings clear = sunAtElevation(20.0f);
    clear.haze = 0.0f;
    rm::SkySettings hazy = clear;
    hazy.haze = 8.0f;
    CHECK(rm::evaluateSkyLighting(hazy).sunColor.g < rm::evaluateSkyLighting(clear).sunColor.g);

    rm::SkySettings brighter = clear;
    brighter.sunIntensity = clear.sunIntensity * 2.0f;
    const rm::SkyLighting base = rm::evaluateSkyLighting(clear);
    const rm::SkyLighting doubled = rm::evaluateSkyLighting(brighter);
    CHECK(doubled.sunColor.g == Catch::Approx(base.sunColor.g * 2.0f));
    CHECK(doubled.ambientColor.b == Catch::Approx(base.ambientColor.b * 2.0f));
}

TEST_CASE("Sky settings validation", "[renderer][sky]")
{
    CHECK(rm::isValid(rm::SkySettings{}));
    CHECK(rm::isValid(rm::SkySettings{.sunIntensity = 0.0f, .haze = 0.0f}));
    CHECK_FALSE(rm::isValid(rm::SkySettings{.sunDirection = glm::vec3(0.0f)}));
    CHECK_FALSE(rm::isValid(rm::SkySettings{.sunIntensity = -1.0f}));
    CHECK_FALSE(rm::isValid(rm::SkySettings{.haze = -0.5f}));
    CHECK_FALSE(rm::isValid(rm::SkySettings{.exposure = 0.0f}));
}
