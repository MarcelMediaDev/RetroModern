// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/CameraTests.cpp
//  Description: Unit tests for camera orientation, the view matrix and the reverse-Z projection.
// =====================================================================================================================

#include "Engine/Renderer/Camera.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>

namespace
{

// Projects a world-space point and returns normalised device coordinates (depth in [0, 1]).
glm::vec3 project(const rm::Camera& camera, const glm::vec3& point, float aspectRatio = 1.0f)
{
    const glm::vec4 clip = camera.projectionMatrix(aspectRatio) * camera.viewMatrix() * glm::vec4(point, 1.0f);
    return glm::vec3(clip) / clip.w;
}

} // namespace

TEST_CASE("A default camera looks down -Z", "[renderer][camera]")
{
    const rm::Camera camera;
    const glm::vec3 forward = camera.forward();
    CHECK(forward.x == Catch::Approx(0.0f).margin(1e-6));
    CHECK(forward.y == Catch::Approx(0.0f).margin(1e-6));
    CHECK(forward.z == Catch::Approx(-1.0f));
}

TEST_CASE("+X appears on the right and +Y at the top for a default camera", "[renderer][camera]")
{
    const rm::Camera camera;
    CHECK(project(camera, {1.0f, 0.0f, -5.0f}).x > 0.0f);
    CHECK(project(camera, {0.0f, 1.0f, -5.0f}).y > 0.0f);

    // Turned to face -X (camera's right is then -Z).
    rm::Camera turned;
    turned.lookAt({-1.0f, 0.0f, 0.0f});
    CHECK(project(turned, {-5.0f, 0.0f, -1.0f}).x > 0.0f);
}

TEST_CASE("lookAt turns the camera towards the target", "[renderer][camera]")
{
    rm::Camera camera;
    camera.position = {3.0f, 2.0f, 5.0f};
    camera.lookAt({0.0f, 0.0f, 0.0f});
    const glm::vec3 expected = glm::normalize(-camera.position);
    CHECK(glm::dot(camera.forward(), expected) == Catch::Approx(1.0f));

    const glm::vec3 centre = project(camera, {0.0f, 0.0f, 0.0f});
    CHECK(centre.x == Catch::Approx(0.0f).margin(1e-5));
    CHECK(centre.y == Catch::Approx(0.0f).margin(1e-5));
}

TEST_CASE("lookAt handles targets straight above or below and at the camera position", "[renderer][camera]")
{
    rm::Camera camera;
    camera.lookAt({0.0f, -10.0f, 0.0f});
    CHECK(camera.forward().y == Catch::Approx(-1.0f));

    const glm::quat before = camera.rotation;
    camera.lookAt(camera.position);
    CHECK(camera.rotation == before);
}

TEST_CASE("The projection maps the near plane to depth 1 and the far plane to depth 0", "[renderer][camera]")
{
    rm::Camera camera;
    camera.nearPlane = 0.5f;
    camera.farPlane = 200.0f;

    CHECK(project(camera, {0.0f, 0.0f, -0.5f}).z == Catch::Approx(1.0f));
    CHECK(project(camera, {0.0f, 0.0f, -200.0f}).z == Catch::Approx(0.0f).margin(1e-6));

    const float nearer = project(camera, {0.0f, 0.0f, -10.0f}).z;
    const float farther = project(camera, {0.0f, 0.0f, -50.0f}).z;
    CHECK(nearer > farther);
    CHECK(farther > 0.0f);
    CHECK(nearer < 1.0f);
}

TEST_CASE("The projection respects field of view and aspect ratio", "[renderer][camera]")
{
    rm::Camera camera;
    camera.verticalFov = glm::radians(90.0f);
    // With a 90 degree vertical field of view, a point as far above the axis as it is in front lies on the top edge.
    CHECK(project(camera, {0.0f, 4.0f, -4.0f}).y == Catch::Approx(1.0f));
    // A 2:1 aspect ratio makes the horizontal extent twice as wide.
    CHECK(project(camera, {8.0f, 0.0f, -4.0f}, 2.0f).x == Catch::Approx(1.0f));
}
