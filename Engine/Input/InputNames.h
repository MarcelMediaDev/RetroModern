// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Input/InputNames.h
//  Description: The names keys and mouse buttons have in text, as scripts and settings write them.
// =====================================================================================================================

#pragma once

#include "Engine/Input/InputTypes.h"

#include <optional>
#include <string_view>

namespace rm
{

// The key called `name`, ignoring case: "W", "Space", "LeftShift", "Num1", "F5", "Escape", "Up" (the enumerators of
// Key). Empty for other text, and for "Unknown".
[[nodiscard]] std::optional<Key> keyFromName(std::string_view name);

// "Left", "Middle", "Right", "X1" or "X2", ignoring case.
[[nodiscard]] std::optional<MouseButton> mouseButtonFromName(std::string_view name);
[[nodiscard]] std::optional<GamepadButton> gamepadButtonFromName(std::string_view name);

} // namespace rm
