// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/EditorCameraTests.cpp
//  Description: Unit tests for the editor viewport camera: aiming, flying, orbiting, panning and dollying.
// =====================================================================================================================

#include "Editor/Viewport/EditorCamera.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

#include <cmath>

using Catch::Approx;
using rm::editor::EditorCamera;

namespace
{

void checkNear(const glm::vec3& actual, const glm::vec3& expected)
{
    CHECK(actual.x == Approx(expected.x).margin(1e-4));
    CHECK(actual.y == Approx(expected.y).margin(1e-4));
    CHECK(actual.z == Approx(expected.z).margin(1e-4));
}

} // namespace

TEST_CASE("The editor camera looks at a target, which becomes its pivot", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});
    checkNear(camera.camera().forward(), {0.0f, 0.0f, -1.0f});
    checkNear(camera.pivot(), {0.0f, 0.0f, 0.0f});
    CHECK(camera.distance() == Approx(5.0f));

    camera.lookAt({3.0f, 4.0f, 0.0f}, {0.0f, 0.0f, 0.0f});
    checkNear(camera.pivot(), {0.0f, 0.0f, 0.0f});
    checkNear(camera.camera().forward(), glm::normalize(glm::vec3(-3.0f, -4.0f, 0.0f)));

    // The same point changes nothing.
    camera.lookAt({1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f});
    checkNear(camera.camera().position, {3.0f, 4.0f, 0.0f});
}

TEST_CASE("Flying turns with the mouse and moves along the view", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f});

    camera.fly({0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 1.0f, false);
    checkNear(camera.camera().position, {0.0f, 0.0f, -EditorCamera::kFlySpeed});
    camera.fly({0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, 0.5f, true);
    checkNear(camera.camera().position,
              {EditorCamera::kFlySpeed * EditorCamera::kFastFlyFactor * 0.5f, 0.0f, -EditorCamera::kFlySpeed});

    // Moving the mouse right turns right; moving it down looks down.
    camera.fly({100.0f, 0.0f}, {}, 0.0f, false);
    CHECK(camera.camera().forward().x > 0.0f);
    camera.fly({0.0f, 100.0f}, {}, 0.0f, false);
    CHECK(camera.camera().forward().y < 0.0f);

    // Looking up stops short of straight up.
    camera.fly({0.0f, -100000.0f}, {}, 0.0f, false);
    CHECK(camera.pitch() == Approx(EditorCamera::kMaxPitch));
}

TEST_CASE("Orbiting circles the pivot at the same distance", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 5.0f}, {1.0f, 0.0f, 0.0f});
    const glm::vec3 pivot = camera.pivot();
    const float distance = camera.distance();

    camera.orbit({250.0f, -80.0f});
    checkNear(camera.pivot(), pivot);
    CHECK(glm::length(camera.camera().position - pivot) == Approx(distance));
}

TEST_CASE("Panning moves the pivot sideways with the mouse", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});

    // At distance 5 with a 60 degree view, a 600 pixel tall viewport shows 2 * 5 * tan(30 degrees) metres.
    const float metresPerPixel = 2.0f * 5.0f * std::tan(camera.camera().verticalFov * 0.5f) / 600.0f;
    camera.pan({100.0f, 0.0f}, 600.0f);
    checkNear(camera.pivot(), {-100.0f * metresPerPixel, 0.0f, 0.0f});
    camera.pan({0.0f, 50.0f}, 600.0f);
    checkNear(camera.pivot(), {-100.0f * metresPerPixel, 50.0f * metresPerPixel, 0.0f});
    CHECK(camera.distance() == Approx(5.0f));

    // An empty viewport changes nothing.
    camera.pan({100.0f, 100.0f}, 0.0f);
    checkNear(camera.pivot(), {-100.0f * metresPerPixel, 50.0f * metresPerPixel, 0.0f});
}

TEST_CASE("Focusing frames a sphere without turning", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 10.0f}, {0.0f, 0.0f, 0.0f});
    camera.focus({5.0f, 1.0f, 0.0f}, 2.0f);
    checkNear(camera.pivot(), {5.0f, 1.0f, 0.0f});
    checkNear(camera.camera().forward(), {0.0f, 0.0f, -1.0f});
    // The sphere touches the top and bottom of a 60 degree view at 2 / sin(30 degrees) = 4 m.
    CHECK(camera.distance() == Approx(4.0f));
}

TEST_CASE("Dollying moves towards the pivot within limits", "[editor][camera]")
{
    EditorCamera camera;
    camera.lookAt({0.0f, 0.0f, 10.0f}, {0.0f, 0.0f, 0.0f});

    camera.dolly(1.0f);
    CHECK(camera.distance() == Approx(10.0f * EditorCamera::kDollyStep));
    checkNear(camera.pivot(), {0.0f, 0.0f, 0.0f});
    camera.dolly(-1.0f);
    CHECK(camera.distance() == Approx(10.0f));

    camera.dolly(1000.0f);
    CHECK(camera.distance() == Approx(EditorCamera::kMinDistance));
    checkNear(camera.pivot(), {0.0f, 0.0f, 0.0f});
}
