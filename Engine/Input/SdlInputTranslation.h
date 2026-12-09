// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/SdlInputTranslation.h
//  Description: Converts SDL3 input events into InputState changes. Internal to the platform layer; gameplay code
//               never sees SDL types.
// =====================================================================================================================

#pragma once

#include "Engine/Input/InputTypes.h"

#include <cstdint>

union SDL_Event;

namespace rm
{

class InputState;

[[nodiscard]] Key keyFromSdlScancode(uint32_t scancode);

// Applies a keyboard or mouse event to the state. Returns true if the event was an input event it handled.
bool applySdlKeyboardMouseEvent(const SDL_Event& event, InputState& state);

// Applies a gamepad button or axis event, assuming it comes from the active gamepad.
bool applySdlGamepadEvent(const SDL_Event& event, InputState& state);

} // namespace rm
