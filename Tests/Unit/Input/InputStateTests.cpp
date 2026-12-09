// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Input/InputStateTests.cpp
//  Description: Unit tests for InputState pressed/held/released transitions, mouse accumulation and gamepads.
// =====================================================================================================================

#include "Engine/Input/InputState.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Keys report pressed, held and released across frames", "[input]")
{
    rm::InputState state;

    state.beginFrame();
    state.setKey(rm::Key::W, true);
    CHECK(state.isKeyDown(rm::Key::W));
    CHECK(state.wasKeyPressed(rm::Key::W));

    state.beginFrame();
    CHECK(state.isKeyDown(rm::Key::W));
    CHECK_FALSE(state.wasKeyPressed(rm::Key::W));

    state.beginFrame();
    state.setKey(rm::Key::W, false);
    CHECK_FALSE(state.isKeyDown(rm::Key::W));
    CHECK(state.wasKeyReleased(rm::Key::W));

    state.beginFrame();
    CHECK_FALSE(state.wasKeyReleased(rm::Key::W));
}

TEST_CASE("Mouse delta and wheel accumulate within a frame and reset each frame", "[input]")
{
    rm::InputState state;
    state.beginFrame();
    state.addMouseDelta({2.0f, 1.0f});
    state.addMouseDelta({3.0f, -4.0f});
    state.addMouseWheel({0.0f, 1.0f});
    state.setMousePosition({100.0f, 50.0f});
    CHECK(state.mouseDelta() == glm::vec2(5.0f, -3.0f));
    CHECK(state.mouseWheel() == glm::vec2(0.0f, 1.0f));

    state.beginFrame();
    CHECK(state.mouseDelta() == glm::vec2(0.0f));
    CHECK(state.mouseWheel() == glm::vec2(0.0f));
    CHECK(state.mousePosition() == glm::vec2(100.0f, 50.0f));
}

TEST_CASE("Disconnecting the gamepad clears its buttons and axes", "[input]")
{
    rm::InputState state;
    state.setGamepadConnected(true);
    state.setGamepadButton(rm::GamepadButton::South, true);
    state.setGamepadAxis(rm::GamepadAxis::LeftX, 0.8f);

    state.setGamepadConnected(false);
    CHECK_FALSE(state.isGamepadConnected());
    CHECK_FALSE(state.isGamepadButtonDown(rm::GamepadButton::South));
    CHECK(state.gamepadAxis(rm::GamepadAxis::LeftX) == 0.0f);
}

TEST_CASE("releaseAll releases every held control", "[input]")
{
    rm::InputState state;
    state.setKey(rm::Key::Space, true);
    state.setMouseButton(rm::MouseButton::Left, true);
    state.releaseAll();
    CHECK_FALSE(state.isKeyDown(rm::Key::Space));
    CHECK_FALSE(state.isMouseButtonDown(rm::MouseButton::Left));
}

TEST_CASE("Unknown keys are ignored", "[input]")
{
    rm::InputState state;
    state.setKey(rm::Key::Unknown, true);
    CHECK_FALSE(state.isKeyDown(rm::Key::Unknown));
}
