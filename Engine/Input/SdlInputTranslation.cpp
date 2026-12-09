// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/SdlInputTranslation.cpp
//  Description: SDL3 scancode, mouse and gamepad translation tables and event handling.
// =====================================================================================================================

#include "Engine/Input/SdlInputTranslation.h"

#include "Engine/Input/InputState.h"

#include <SDL3/SDL.h>

#include <array>
#include <utility>

namespace rm
{

namespace
{

constexpr std::array<std::pair<Key, SDL_Scancode>, enumCount<Key>() - 1> kKeyScancodes = {{
    {Key::A, SDL_SCANCODE_A},
    {Key::B, SDL_SCANCODE_B},
    {Key::C, SDL_SCANCODE_C},
    {Key::D, SDL_SCANCODE_D},
    {Key::E, SDL_SCANCODE_E},
    {Key::F, SDL_SCANCODE_F},
    {Key::G, SDL_SCANCODE_G},
    {Key::H, SDL_SCANCODE_H},
    {Key::I, SDL_SCANCODE_I},
    {Key::J, SDL_SCANCODE_J},
    {Key::K, SDL_SCANCODE_K},
    {Key::L, SDL_SCANCODE_L},
    {Key::M, SDL_SCANCODE_M},
    {Key::N, SDL_SCANCODE_N},
    {Key::O, SDL_SCANCODE_O},
    {Key::P, SDL_SCANCODE_P},
    {Key::Q, SDL_SCANCODE_Q},
    {Key::R, SDL_SCANCODE_R},
    {Key::S, SDL_SCANCODE_S},
    {Key::T, SDL_SCANCODE_T},
    {Key::U, SDL_SCANCODE_U},
    {Key::V, SDL_SCANCODE_V},
    {Key::W, SDL_SCANCODE_W},
    {Key::X, SDL_SCANCODE_X},
    {Key::Y, SDL_SCANCODE_Y},
    {Key::Z, SDL_SCANCODE_Z},
    {Key::Num0, SDL_SCANCODE_0},
    {Key::Num1, SDL_SCANCODE_1},
    {Key::Num2, SDL_SCANCODE_2},
    {Key::Num3, SDL_SCANCODE_3},
    {Key::Num4, SDL_SCANCODE_4},
    {Key::Num5, SDL_SCANCODE_5},
    {Key::Num6, SDL_SCANCODE_6},
    {Key::Num7, SDL_SCANCODE_7},
    {Key::Num8, SDL_SCANCODE_8},
    {Key::Num9, SDL_SCANCODE_9},
    {Key::F1, SDL_SCANCODE_F1},
    {Key::F2, SDL_SCANCODE_F2},
    {Key::F3, SDL_SCANCODE_F3},
    {Key::F4, SDL_SCANCODE_F4},
    {Key::F5, SDL_SCANCODE_F5},
    {Key::F6, SDL_SCANCODE_F6},
    {Key::F7, SDL_SCANCODE_F7},
    {Key::F8, SDL_SCANCODE_F8},
    {Key::F9, SDL_SCANCODE_F9},
    {Key::F10, SDL_SCANCODE_F10},
    {Key::F11, SDL_SCANCODE_F11},
    {Key::F12, SDL_SCANCODE_F12},
    {Key::Escape, SDL_SCANCODE_ESCAPE},
    {Key::Enter, SDL_SCANCODE_RETURN},
    {Key::Tab, SDL_SCANCODE_TAB},
    {Key::Backspace, SDL_SCANCODE_BACKSPACE},
    {Key::Space, SDL_SCANCODE_SPACE},
    {Key::Minus, SDL_SCANCODE_MINUS},
    {Key::Equals, SDL_SCANCODE_EQUALS},
    {Key::LeftBracket, SDL_SCANCODE_LEFTBRACKET},
    {Key::RightBracket, SDL_SCANCODE_RIGHTBRACKET},
    {Key::Backslash, SDL_SCANCODE_BACKSLASH},
    {Key::Semicolon, SDL_SCANCODE_SEMICOLON},
    {Key::Apostrophe, SDL_SCANCODE_APOSTROPHE},
    {Key::Grave, SDL_SCANCODE_GRAVE},
    {Key::Comma, SDL_SCANCODE_COMMA},
    {Key::Period, SDL_SCANCODE_PERIOD},
    {Key::Slash, SDL_SCANCODE_SLASH},
    {Key::CapsLock, SDL_SCANCODE_CAPSLOCK},
    {Key::Insert, SDL_SCANCODE_INSERT},
    {Key::Delete, SDL_SCANCODE_DELETE},
    {Key::Home, SDL_SCANCODE_HOME},
    {Key::End, SDL_SCANCODE_END},
    {Key::PageUp, SDL_SCANCODE_PAGEUP},
    {Key::PageDown, SDL_SCANCODE_PAGEDOWN},
    {Key::Right, SDL_SCANCODE_RIGHT},
    {Key::Left, SDL_SCANCODE_LEFT},
    {Key::Down, SDL_SCANCODE_DOWN},
    {Key::Up, SDL_SCANCODE_UP},
    {Key::LeftShift, SDL_SCANCODE_LSHIFT},
    {Key::RightShift, SDL_SCANCODE_RSHIFT},
    {Key::LeftCtrl, SDL_SCANCODE_LCTRL},
    {Key::RightCtrl, SDL_SCANCODE_RCTRL},
    {Key::LeftAlt, SDL_SCANCODE_LALT},
    {Key::RightAlt, SDL_SCANCODE_RALT},
}};

constexpr std::array<Key, SDL_SCANCODE_COUNT> buildScancodeTable()
{
    std::array<Key, SDL_SCANCODE_COUNT> table{};
    table.fill(Key::Unknown);
    for (const auto& [key, scancode] : kKeyScancodes)
    {
        table[static_cast<std::size_t>(scancode)] = key;
    }
    return table;
}

constexpr std::array<Key, SDL_SCANCODE_COUNT> kScancodeToKey = buildScancodeTable();

static_assert(static_cast<int>(GamepadButton::DpadRight) == SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
              "GamepadButton must mirror the first SDL_GamepadButton values");
static_assert(static_cast<int>(GamepadAxis::RightTrigger) == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
              "GamepadAxis must mirror SDL_GamepadAxis");

MouseButton mouseButtonFromSdl(uint8_t button)
{
    switch (button)
    {
    case SDL_BUTTON_LEFT:
        return MouseButton::Left;
    case SDL_BUTTON_MIDDLE:
        return MouseButton::Middle;
    case SDL_BUTTON_RIGHT:
        return MouseButton::Right;
    case SDL_BUTTON_X1:
        return MouseButton::X1;
    case SDL_BUTTON_X2:
        return MouseButton::X2;
    default:
        return MouseButton::Count;
    }
}

} // namespace

Key keyFromSdlScancode(uint32_t scancode)
{
    return scancode < kScancodeToKey.size() ? kScancodeToKey[scancode] : Key::Unknown;
}

bool applySdlKeyboardMouseEvent(const SDL_Event& event, InputState& state)
{
    switch (event.type)
    {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        state.setKey(keyFromSdlScancode(event.key.scancode), event.type == SDL_EVENT_KEY_DOWN);
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        state.setMousePosition({event.motion.x, event.motion.y});
        state.addMouseDelta({event.motion.xrel, event.motion.yrel});
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        state.setMouseButton(mouseButtonFromSdl(event.button.button), event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
        return true;
    case SDL_EVENT_MOUSE_WHEEL:
        state.addMouseWheel({event.wheel.x, event.wheel.y});
        return true;
    default:
        return false;
    }
}

bool applySdlGamepadEvent(const SDL_Event& event, InputState& state)
{
    switch (event.type)
    {
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        if (event.gbutton.button < enumCount<GamepadButton>())
        {
            state.setGamepadButton(static_cast<GamepadButton>(event.gbutton.button),
                                   event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
        }
        return true;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (event.gaxis.axis < enumCount<GamepadAxis>())
        {
            state.setGamepadAxis(static_cast<GamepadAxis>(event.gaxis.axis),
                                 static_cast<float>(event.gaxis.value) / static_cast<float>(SDL_JOYSTICK_AXIS_MAX));
        }
        return true;
    default:
        return false;
    }
}

} // namespace rm
