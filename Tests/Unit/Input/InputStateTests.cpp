// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Input/InputStateTests.cpp
//  Description: Unit tests for InputState pressed/held/released transitions, mouse accumulation and gamepads.
// =====================================================================================================================

#include "Engine/Input/DevelopmentInput.h"
#include "Engine/Input/InputState.h"

#include <catch2/catch_test_macros.hpp>

#if defined(RM_ENABLE_ASSERTS)
#include <limits>

TEST_CASE("Development input uses regular button edges and recovers from a lost client", "[input][development]")
{
    rm::InputState state;
    rm::DevelopmentInput simulation;
    const auto frame = [&]
    {
        state.beginFrame();
        simulation.beginFrame(state);
    };
    state.setKey(rm::Key::Q, true);
    frame();
    REQUIRE(simulation.apply(state, "key", "Space", 1, 0));
    REQUIRE(simulation.apply(state, "mouse", "Left", 1, 0));
    REQUIRE(simulation.apply(state, "gamepad", "South", 1, 0));
    REQUIRE(simulation.apply(state, "axis", "LeftX", -0.5f, 0));
    REQUIRE(simulation.apply(state, "move", "", 12, 20));
    REQUIRE(simulation.apply(state, "delta", "", -2, 6));
    REQUIRE(simulation.apply(state, "wheel", "", 0, 1));
    CHECK(state.wasKeyPressed(rm::Key::Space));
    CHECK(state.wasMouseButtonPressed(rm::MouseButton::Left));
    CHECK(state.wasGamepadButtonPressed(rm::GamepadButton::South));
    CHECK(state.isGamepadConnected());
    CHECK(state.gamepadAxis(rm::GamepadAxis::LeftX) == -0.5f);
    CHECK(state.mousePosition() == glm::vec2(12, 20));
    CHECK(state.mouseDelta() == glm::vec2(-2, 6));
    CHECK(state.mouseWheel() == glm::vec2(0, 1));
    for (int i = 0; i < 599; ++i)
    {
        frame();
    }
    CHECK(state.isKeyDown(rm::Key::Space));
    CHECK_FALSE(state.wasKeyPressed(rm::Key::Space));
    CHECK(state.mouseWheel() == glm::vec2(0));
    frame();
    CHECK(state.wasKeyReleased(rm::Key::Space));
    CHECK(state.wasMouseButtonReleased(rm::MouseButton::Left));
    CHECK(state.wasGamepadButtonReleased(rm::GamepadButton::South));
    CHECK_FALSE(state.isGamepadConnected());
    CHECK(state.isKeyDown(rm::Key::Q));
}

TEST_CASE("Development input rejects malformed events and resets only its own controls", "[input][development]")
{
    rm::InputState state;
    rm::DevelopmentInput simulation;
    CHECK_FALSE(simulation.apply(state, "key", "Unknown", 1, 0));
    CHECK_FALSE(simulation.apply(state, "mouse", "Left", 2, 0));
    CHECK_FALSE(simulation.apply(state, "gamepad", "Invalid", 1, 0));
    CHECK_FALSE(simulation.apply(state, "axis", "RightTrigger", -1, 0));
    CHECK_FALSE(simulation.apply(state, "move", "", std::numeric_limits<float>::infinity(), 0));
    CHECK_FALSE(state.isGamepadConnected());
    state.setGamepadConnected(true);
    state.setGamepadAxis(rm::GamepadAxis::LeftX, 0.25f);
    REQUIRE(simulation.apply(state, "axis", "LeftX", 1, 0));
    REQUIRE(simulation.apply(state, "key", "W", 1, 0));
    state.beginFrame();
    simulation.beginFrame(state);
    REQUIRE(simulation.apply(state, "key", "W", 0, 0));
    CHECK(state.wasKeyReleased(rm::Key::W));
    REQUIRE(simulation.apply(state, "reset", "", 0, 0));
    CHECK(state.isGamepadConnected());
    CHECK(state.gamepadAxis(rm::GamepadAxis::LeftX) == 0.25f);
}
#endif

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
