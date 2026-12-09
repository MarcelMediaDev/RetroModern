// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Input/SdlInputTranslationTests.cpp
//  Description: Unit tests for translating SDL3 keyboard, mouse and gamepad events into InputState changes.
// =====================================================================================================================

#include "Engine/Input/InputState.h"
#include "Engine/Input/SdlInputTranslation.h"

#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SDL scancodes map to engine keys", "[input][sdl]")
{
    CHECK(rm::keyFromSdlScancode(SDL_SCANCODE_W) == rm::Key::W);
    CHECK(rm::keyFromSdlScancode(SDL_SCANCODE_ESCAPE) == rm::Key::Escape);
    CHECK(rm::keyFromSdlScancode(SDL_SCANCODE_RALT) == rm::Key::RightAlt);
    CHECK(rm::keyFromSdlScancode(SDL_SCANCODE_KP_5) == rm::Key::Unknown);
    CHECK(rm::keyFromSdlScancode(100000) == rm::Key::Unknown);
}

TEST_CASE("SDL key and mouse events update the input state", "[input][sdl]")
{
    rm::InputState state;

    SDL_Event key{};
    key.type = SDL_EVENT_KEY_DOWN;
    key.key.scancode = SDL_SCANCODE_SPACE;
    CHECK(rm::applySdlKeyboardMouseEvent(key, state));
    CHECK(state.isKeyDown(rm::Key::Space));

    SDL_Event button{};
    button.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    button.button.button = SDL_BUTTON_RIGHT;
    CHECK(rm::applySdlKeyboardMouseEvent(button, state));
    CHECK(state.isMouseButtonDown(rm::MouseButton::Right));

    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    CHECK_FALSE(rm::applySdlKeyboardMouseEvent(quit, state));
}

TEST_CASE("SDL gamepad events update buttons and normalised axes", "[input][sdl]")
{
    rm::InputState state;

    SDL_Event button{};
    button.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    button.gbutton.button = SDL_GAMEPAD_BUTTON_START;
    CHECK(rm::applySdlGamepadEvent(button, state));
    CHECK(state.isGamepadButtonDown(rm::GamepadButton::Start));

    SDL_Event axis{};
    axis.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    axis.gaxis.axis = SDL_GAMEPAD_AXIS_LEFTY;
    axis.gaxis.value = SDL_JOYSTICK_AXIS_MAX;
    CHECK(rm::applySdlGamepadEvent(axis, state));
    CHECK(state.gamepadAxis(rm::GamepadAxis::LeftY) == 1.0f);
}
