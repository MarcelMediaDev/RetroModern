// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/ShadowFittingTests.cpp
//  Description: Unit tests for the shadow map projections: the sun map covers the shadow distance, casters land on
//               the texels of the surfaces they shade and are closer to the light, the map stays on a fixed texel
//               grid while the camera moves, and spot maps cover the light's cone and range.
// =====================================================================================================================

#include "Engine/Renderer/ShadowFitting.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/vec4.hpp>

#include <array>
#include <cmath>

namespace
{

constexpr uint32_t kResolution = 2048;
constexpr float kAspectRatio = 16.0f / 9.0f;
const glm::vec3 kDirectionToSun = glm::normalize(glm::vec3(-0.44f, 0.61f, -0.66f));

// Shadow map texture coordinates (x, y) and depth; inside the map when all three are in [0, 1].
struct MapPoint
{
    glm::vec3 coord{0.0f};
    float w = 0.0f;
};

MapPoint project(const glm::mat4& matrix, const glm::vec3& position)
{
    const glm::vec4 clip = matrix * glm::vec4(position, 1.0f);
    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    return MapPoint{.coord = {ndc.x * 0.5f + 0.5f, ndc.y * 0.5f + 0.5f, ndc.z}, .w = clip.w};
}

bool inside(const MapPoint& point)
{
    const glm::vec3& coord = point.coord;
    return point.w > 0.0f && coord.x >= 0.0f && coord.x <= 1.0f && coord.y >= 0.0f && coord.y <= 1.0f &&
           coord.z >= 0.0f && coord.z <= 1.0f;
}

rm::Camera orbitCamera(float angle)
{
    rm::Camera camera;
    camera.position = {7.0f * std::sin(angle), 3.5f, 7.0f * std::cos(angle)};
    camera.lookAt({0.0f, 0.5f, 0.0f});
    return camera;
}

rm::Light spotLight()
{
    return rm::Light{.type = rm::LightType::Spot,
                     .position = {0.0f, 4.0f, 0.0f},
                     .direction = {0.0f, -1.0f, 0.0f},
                     .range = 10.0f,
                     .innerConeAngle = 0.3f,
                     .outerConeAngle = 0.45f};
}

} // namespace

TEST_CASE("The sun shadow map covers what the camera sees up to the shadow distance", "[renderer][shadows]")
{
    const rm::Camera camera = orbitCamera(0.3f);
    const float distance = 40.0f;
    const rm::SunShadowFit fit = rm::fitSunShadow(camera, kAspectRatio, kDirectionToSun, distance, kResolution);

    const float tanHalfFov = std::tan(camera.verticalFov * 0.5f);
    for (const float depth : {camera.nearPlane, 1.0f, 10.0f, distance * 0.99f})
    {
        const float halfHeight = depth * tanHalfFov;
        const float halfWidth = halfHeight * kAspectRatio;
        for (const glm::vec2 corner : std::array<glm::vec2, 5>{{{0, 0}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}}})
        {
            const glm::vec3 viewPoint{corner.x * halfWidth, corner.y * halfHeight, -depth};
            const glm::vec3 world = camera.position + camera.rotation * viewPoint;
            CHECK(inside(project(fit.matrix, world)));
        }
    }
    CHECK(fit.texelSize > 0.0f);
}

TEST_CASE("A sun shadow caster lands on the texel of the surface it shades and is closer to the sun",
          "[renderer][shadows]")
{
    const rm::Camera camera = orbitCamera(0.0f);
    const rm::SunShadowFit fit = rm::fitSunShadow(camera, kAspectRatio, kDirectionToSun, 40.0f, kResolution);

    const glm::vec3 surface{1.0f, 0.0f, 1.0f};
    const MapPoint shaded = project(fit.matrix, surface);
    for (const float height : {0.5f, 2.0f, 30.0f})
    {
        const MapPoint caster = project(fit.matrix, surface + kDirectionToSun * height);
        REQUIRE(inside(caster));
        CHECK(caster.coord.x == Catch::Approx(shaded.coord.x).margin(1e-5));
        CHECK(caster.coord.y == Catch::Approx(shaded.coord.y).margin(1e-5));
        CHECK(caster.coord.z > shaded.coord.z); // reverse-Z: closer to the light is larger
    }
}

TEST_CASE("The sun shadow map stays on a fixed texel grid while the camera moves and turns", "[renderer][shadows]")
{
    const glm::vec3 worldPoint{0.3f, 0.0f, -0.7f};
    const auto texelOffset = [&](const rm::Camera& camera, float& texelSize)
    {
        const rm::SunShadowFit fit = rm::fitSunShadow(camera, kAspectRatio, kDirectionToSun, 40.0f, kResolution);
        texelSize = fit.texelSize;
        const glm::vec2 texel = glm::vec2(project(fit.matrix, worldPoint).coord) * static_cast<float>(kResolution);
        return texel - glm::floor(texel);
    };

    float referenceSize = 0.0f;
    const glm::vec2 reference = texelOffset(orbitCamera(0.0f), referenceSize);
    for (const float angle : {0.001f, 0.01f, 0.37f, 1.5f})
    {
        float texelSize = 0.0f;
        const glm::vec2 offset = texelOffset(orbitCamera(angle), texelSize);
        CHECK(texelSize == referenceSize);
        CHECK(offset.x == Catch::Approx(reference.x).margin(2e-3));
        CHECK(offset.y == Catch::Approx(reference.y).margin(2e-3));
    }
}

TEST_CASE("A spot shadow map covers the light's cone and range", "[renderer][shadows]")
{
    const rm::Light spot = spotLight();
    const rm::SpotShadowFit fit = rm::fitSpotShadow(spot, 1024);

    const MapPoint center = project(fit.matrix, {0.0f, 0.0f, 0.0f});
    REQUIRE(inside(center));
    CHECK(center.coord.x == Catch::Approx(0.5f).margin(1e-5));
    CHECK(center.coord.y == Catch::Approx(0.5f).margin(1e-5));

    const float edge = 4.0f * std::tan(spot.outerConeAngle);
    CHECK(inside(project(fit.matrix, {edge, 0.0f, 0.0f})));
    CHECK(inside(project(fit.matrix, {0.0f, 0.0f, -edge})));

    CHECK(project(fit.matrix, {0.0f, 2.0f, 0.0f}).coord.z > center.coord.z);          // closer to the light
    CHECK_FALSE(inside(project(fit.matrix, {0.0f, 4.0f - spot.range - 1.0f, 0.0f}))); // beyond the range
    CHECK_FALSE(inside(project(fit.matrix, {0.0f, 5.0f, 0.0f})));                     // behind the light
    CHECK(fit.texelSizePerMetre > 0.0f);
}
