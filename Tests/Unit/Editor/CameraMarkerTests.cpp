// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Editor/CameraMarkerTests.cpp
//  Description: Unit tests for the Scene View's camera marker and frustum lines.
// =====================================================================================================================

#include "Editor/Viewport/CameraMarker.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>

using Catch::Approx;
namespace editor = rm::editor;

TEST_CASE("The camera marker is a pyramid with the camera's field of view and an up triangle", "[editor][camera]")
{
    const rm::Camera camera{.position = {1.0f, 2.0f, 3.0f}, .verticalFov = glm::radians(90.0f)};
    const std::vector<editor::LineSegment> lines = editor::cameraMarkerLines(camera, 2.0f);
    REQUIRE(lines.size() == 11); // 4 edges from the position, the rectangle, the triangle

    // tan(45 degrees) = 1, so the rectangle 0.6 m ahead is 0.6 m high either side and twice as wide.
    const float depth = editor::kCameraMarkerLength;
    for (std::size_t edge = 0; edge < 4; ++edge)
    {
        CHECK(lines[edge].start == camera.position);
        const glm::vec3 offset = lines[edge].end - camera.position;
        CHECK(offset.z == Approx(-depth));
        CHECK(std::abs(offset.y) == Approx(depth));
        CHECK(std::abs(offset.x) == Approx(depth * 2.0f));
    }
    for (std::size_t edge = 8; edge < 11; ++edge)
    {
        CHECK(lines[edge].start.y > camera.position.y + depth);
        CHECK(lines[edge].end.y > camera.position.y + depth);
    }
    const auto tip = std::ranges::max_element(lines, {}, [](const editor::LineSegment& line) { return line.end.y; });
    CHECK(tip->end.x == Approx(camera.position.x));
}

TEST_CASE("The camera marker turns with the camera", "[editor][camera]")
{
    // A quarter turn to the left looks along -X.
    const rm::Camera camera{.rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f))};
    for (const editor::LineSegment& line : editor::cameraMarkerLines(camera, 1.0f))
    {
        CHECK(line.end.x < 0.0f);
    }
}

TEST_CASE("The frustum lines join the near and far planes", "[editor][camera]")
{
    const rm::Camera camera{.verticalFov = glm::radians(90.0f), .nearPlane = 0.5f, .farPlane = 20.0f};
    const std::vector<editor::LineSegment> lines = editor::cameraFrustumLines(camera, 1.0f);
    REQUIRE(lines.size() == 12);
    for (std::size_t edge = 0; edge < 4; ++edge)
    {
        CHECK(lines[edge].start.z == Approx(-0.5f));
        CHECK(lines[4 + edge].start.z == Approx(-20.0f));
        CHECK(std::abs(lines[4 + edge].start.x) == Approx(20.0f));
        CHECK(lines[8 + edge].start.z == Approx(-0.5f));
        CHECK(lines[8 + edge].end.z == Approx(-20.0f));
    }
}
