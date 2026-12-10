// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/GizmoTests.cpp
//  Description: Unit tests for turning gizmo results into object transforms.
// =====================================================================================================================

#include "Editor/Viewport/Gizmo.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <cmath>

using rm::editor::GizmoOperation;

namespace
{

bool closeTo(const glm::vec3& a, const glm::vec3& b)
{
    return glm::length(a - b) < 1e-4f;
}

// A parent turned 90 degrees around Y, scaled by 2 and moved, so local and world values differ.
const glm::mat4 kParent = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 0.0f, 0.0f)),
                                                 glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)),
                                     glm::vec3(2.0f));

rm::TransformComponent makeChild()
{
    return rm::TransformComponent{.position = {1.0f, 2.0f, 3.0f},
                                  .rotation = glm::angleAxis(0.3f, glm::vec3(1.0f, 0.0f, 0.0f)),
                                  .scale = {1.0f, -1.5f, 1.0f}};
}

} // namespace

TEST_CASE("Moving with the gizmo changes only the local position", "[editor][gizmo]")
{
    const rm::TransformComponent child = makeChild();
    const glm::mat4 world =
        glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 4.0f, 0.0f)) * kParent * child.localMatrix();
    const rm::TransformComponent moved = rm::editor::applyGizmo(child, kParent, world, GizmoOperation::Move);
    // 4 m up in the world is 2 m up under a parent scaled by 2.
    CHECK(closeTo(moved.position, child.position + glm::vec3(0.0f, 2.0f, 0.0f)));
    CHECK(moved.rotation == child.rotation);
    CHECK(moved.scale == child.scale);
}

TEST_CASE("Rotating and scaling with the gizmo keep the other values", "[editor][gizmo]")
{
    const rm::TransformComponent child = makeChild();
    const glm::mat4 world = kParent * child.localMatrix();

    rm::TransformComponent turned = child;
    turned.rotation = child.rotation * glm::angleAxis(glm::radians(30.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    const rm::TransformComponent rotated =
        rm::editor::applyGizmo(child, kParent, kParent * turned.localMatrix(), GizmoOperation::Rotate);
    CHECK(rotated.position == child.position);
    CHECK(rotated.scale == child.scale);
    CHECK(std::abs(glm::dot(rotated.rotation, turned.rotation)) > 0.9999f);

    // The mirrored Y axis stays mirrored.
    const rm::TransformComponent scaled = rm::editor::applyGizmo(
        child, kParent, world * glm::scale(glm::mat4(1.0f), glm::vec3(2.0f, 2.0f, 1.0f)), GizmoOperation::Scale);
    CHECK(closeTo(scaled.scale, glm::vec3(2.0f, -3.0f, 1.0f)));
    CHECK(scaled.position == child.position);
    CHECK(scaled.rotation == child.rotation);
}

TEST_CASE("Each gizmo operation snaps by its own step", "[editor][gizmo]")
{
    rm::editor::GizmoSettings settings{.moveStep = 0.25f, .rotateStepDegrees = 45.0f, .scaleStep = 0.5f};
    settings.operation = GizmoOperation::Move;
    CHECK(rm::editor::snapStep(settings) == 0.25f);
    settings.operation = GizmoOperation::Rotate;
    CHECK(rm::editor::snapStep(settings) == 45.0f);
    settings.operation = GizmoOperation::Scale;
    CHECK(rm::editor::snapStep(settings) == 0.5f);
}
