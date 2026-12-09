// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/InputTypes.h
//  Description: Engine-side identifiers for keyboard keys, mouse buttons and gamepad controls. Gameplay code uses
//               these instead of SDL values so the platform layer stays replaceable.
// =====================================================================================================================

#pragma once

#include <cstddef>
#include <cstdint>

namespace rm
{

enum class Key : uint8_t
{
    Unknown,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    Num0,
    Num1,
    Num2,
    Num3,
    Num4,
    Num5,
    Num6,
    Num7,
    Num8,
    Num9,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    Escape,
    Enter,
    Tab,
    Backspace,
    Space,
    Minus,
    Equals,
    LeftBracket,
    RightBracket,
    Backslash,
    Semicolon,
    Apostrophe,
    Grave,
    Comma,
    Period,
    Slash,
    CapsLock,
    Insert,
    Delete,
    Home,
    End,
    PageUp,
    PageDown,
    Right,
    Left,
    Down,
    Up,
    LeftShift,
    RightShift,
    LeftCtrl,
    RightCtrl,
    LeftAlt,
    RightAlt,
    Count,
};

enum class MouseButton : uint8_t
{
    Left,
    Middle,
    Right,
    X1,
    X2,
    Count,
};

// Positional names (South = A on Xbox, Cross on PlayStation) so bindings work on every controller.
enum class GamepadButton : uint8_t
{
    South,
    East,
    West,
    North,
    Back,
    Guide,
    Start,
    LeftStick,
    RightStick,
    LeftShoulder,
    RightShoulder,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
    Count,
};

enum class GamepadAxis : uint8_t
{
    LeftX,
    LeftY,
    RightX,
    RightY,
    LeftTrigger,
    RightTrigger,
    Count,
};

template <typename Enum>
[[nodiscard]] constexpr std::size_t enumCount()
{
    return static_cast<std::size_t>(Enum::Count);
}

template <typename Enum>
[[nodiscard]] constexpr std::size_t enumIndex(Enum value)
{
    return static_cast<std::size_t>(value);
}

} // namespace rm
