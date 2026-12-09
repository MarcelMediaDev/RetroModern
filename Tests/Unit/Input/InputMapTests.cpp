// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Input/InputMapTests.cpp
//  Description: Unit tests for named actions and axes: multiple bindings, key axes, gamepad dead zones and
//               unknown-name warnings.
// =====================================================================================================================

#include "Engine/Input/InputMap.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("An action is down when any of its bindings is held", "[input][actions]")
{
    rm::InputMap map;
    map.bindAction("Jump", rm::Key::Space);
    map.bindAction("Jump", rm::GamepadButton::South);

    rm::InputState state;
    state.beginFrame();
    CHECK_FALSE(map.isActionDown(state, "Jump"));

    state.setGamepadButton(rm::GamepadButton::South, true);
    CHECK(map.isActionDown(state, "Jump"));
    CHECK(map.wasActionPressed(state, "Jump"));

    state.beginFrame();
    state.setGamepadButton(rm::GamepadButton::South, false);
    CHECK(map.wasActionReleased(state, "Jump"));
}

TEST_CASE("Mouse buttons can be bound to actions", "[input][actions]")
{
    rm::InputMap map;
    map.bindAction("Fire", rm::MouseButton::Left);
    rm::InputState state;
    state.setMouseButton(rm::MouseButton::Left, true);
    CHECK(map.isActionDown(state, "Fire"));
}

TEST_CASE("Key axes combine negative and positive keys", "[input][axes]")
{
    rm::InputMap map;
    map.bindAxis("MoveX", rm::KeyAxisBinding{rm::Key::A, rm::Key::D});
    rm::InputState state;

    CHECK(map.axisValue(state, "MoveX") == 0.0f);
    state.setKey(rm::Key::D, true);
    CHECK(map.axisValue(state, "MoveX") == 1.0f);
    state.setKey(rm::Key::A, true);
    CHECK(map.axisValue(state, "MoveX") == 0.0f);
    state.setKey(rm::Key::D, false);
    CHECK(map.axisValue(state, "MoveX") == -1.0f);
}

TEST_CASE("Gamepad axes apply the dead zone, rescale and invert", "[input][axes]")
{
    rm::InputMap map;
    map.bindAxis("LookY", rm::GamepadAxisBinding{rm::GamepadAxis::RightY, 0.2f, true});
    rm::InputState state;

    state.setGamepadAxis(rm::GamepadAxis::RightY, 0.1f);
    CHECK(map.axisValue(state, "LookY") == 0.0f);

    state.setGamepadAxis(rm::GamepadAxis::RightY, 0.6f);
    CHECK(map.axisValue(state, "LookY") == Catch::Approx(-0.5f));

    state.setGamepadAxis(rm::GamepadAxis::RightY, 1.0f);
    CHECK(map.axisValue(state, "LookY") == Catch::Approx(-1.0f));
}

TEST_CASE("Combined axis bindings are clamped to [-1, 1]", "[input][axes]")
{
    rm::InputMap map;
    map.bindAxis("MoveX", rm::KeyAxisBinding{rm::Key::A, rm::Key::D});
    map.bindAxis("MoveX", rm::GamepadAxisBinding{rm::GamepadAxis::LeftX, 0.0f, false});
    rm::InputState state;
    state.setKey(rm::Key::D, true);
    state.setGamepadAxis(rm::GamepadAxis::LeftX, 1.0f);
    CHECK(map.axisValue(state, "MoveX") == 1.0f);
}

TEST_CASE("Querying an unknown action warns once and returns false", "[input][actions]")
{
    const rm::test::LogCapture capture;
    rm::InputMap map;
    rm::InputState state;

    CHECK_FALSE(map.isActionDown(state, "Missing"));
    CHECK_FALSE(map.wasActionPressed(state, "Missing"));
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);
    CHECK_FALSE(map.hasAction("Missing"));
}
