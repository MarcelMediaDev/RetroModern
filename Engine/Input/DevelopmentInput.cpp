// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Input/DevelopmentInput.cpp
//  Description: Validates and applies bridge input without sending operating system events.
// =====================================================================================================================

#include "Engine/Input/DevelopmentInput.h"

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Input/InputNames.h"

#include <algorithm>
#include <cmath>

namespace rm
{

void DevelopmentInput::beginFrame(InputState& input)
{
    if (m_framesLeft && --m_framesLeft == 0)
    {
        reset(input);
    }
}

void DevelopmentInput::connect(InputState& input)
{
    if (!input.isGamepadConnected())
    {
        m_connected = true;
        input.setGamepadConnected(true);
    }
}

void DevelopmentInput::reset(InputState& input)
{
    for (size_t i = 0; i < m_keys.size(); ++i)
    {
        if (m_keys.test(i))
        {
            input.setKey(static_cast<Key>(i), false);
        }
    }
    for (size_t i = 0; i < m_mouse.size(); ++i)
    {
        if (m_mouse.test(i))
        {
            input.setMouseButton(static_cast<MouseButton>(i), false);
        }
    }
    for (size_t i = 0; i < m_buttons.size(); ++i)
    {
        if (m_buttons.test(i))
        {
            input.setGamepadButton(static_cast<GamepadButton>(i), false);
        }
    }
    for (size_t i = 0; i < m_axes.size(); ++i)
    {
        const auto axis = static_cast<GamepadAxis>(i);
        if (m_axes.test(i) && input.gamepadAxis(axis) == m_values[i])
        {
            input.setGamepadAxis(axis, m_previous[i]);
        }
    }
    if (m_connected)
    {
        input.setGamepadConnected(false);
    }
    *this = {};
}

Result<void> DevelopmentInput::apply(InputState& input, std::string_view kind, std::string_view control, float x,
                                     float y)
{
    if (!std::isfinite(x) || !std::isfinite(y) || std::abs(x) > 65535 || std::abs(y) > 65535)
    {
        return makeError(ErrorCode::InvalidArgument, "Input coordinates must be finite and within 65535 units");
    }
    if (kind == "reset")
    {
        reset(input);
        return {};
    }
    if (kind == "move")
    {
        input.setMousePosition({x, y});
    }
    else if (kind == "delta")
    {
        input.addMouseDelta({x, y});
    }
    else if (kind == "wheel")
    {
        input.addMouseWheel({x, y});
    }
    else if (kind == "axis")
    {
        static constexpr std::array<std::string_view, enumCount<GamepadAxis>()> names{
            "LeftX", "LeftY", "RightX", "RightY", "LeftTrigger", "RightTrigger"};
        const auto found = std::ranges::find(names, control);
        if (found == names.end())
        {
            return makeError(ErrorCode::InvalidArgument, "Unknown gamepad axis");
        }
        const auto index = static_cast<size_t>(found - names.begin());
        const auto axis = static_cast<GamepadAxis>(index);
        const bool trigger = axis == GamepadAxis::LeftTrigger || axis == GamepadAxis::RightTrigger;
        if (x < (trigger ? 0.0f : -1.0f) || x > 1.0f)
        {
            return makeError(ErrorCode::InvalidArgument, "Gamepad axis out of range");
        }
        connect(input);
        if (!m_axes.test(index))
        {
            m_previous[index] = input.gamepadAxis(axis);
        }
        m_axes.set(index);
        m_values[index] = x;
        input.setGamepadAxis(axis, x);
    }
    else
    {
        if (x != 0 && x != 1)
        {
            return makeError(ErrorCode::InvalidArgument, "Button state must be 0 or 1");
        }
        const bool down = x == 1;
        // A synthetic release must not cancel an unrelated physical press.
        const auto claim = [down](auto& held, auto button, bool current)
        {
            const auto index = enumIndex(button);
            if (current && !held.test(index))
            {
                return false;
            }
            held.set(index, down);
            return true;
        };
        if (kind == "key")
        {
            const auto key = keyFromName(control);
            if (!key)
            {
                return makeError(ErrorCode::InvalidArgument, "Unknown key");
            }
            if (claim(m_keys, *key, input.isKeyDown(*key)))
            {
                input.setKey(*key, down);
            }
        }
        else if (kind == "mouse")
        {
            const auto button = mouseButtonFromName(control);
            if (!button)
            {
                return makeError(ErrorCode::InvalidArgument, "Unknown mouse button");
            }
            if (claim(m_mouse, *button, input.isMouseButtonDown(*button)))
            {
                input.setMouseButton(*button, down);
            }
        }
        else if (kind == "gamepad")
        {
            const auto button = gamepadButtonFromName(control);
            if (!button)
            {
                return makeError(ErrorCode::InvalidArgument, "Unknown gamepad button");
            }
            if (down)
            {
                connect(input);
            }
            if (claim(m_buttons, *button, input.isGamepadButtonDown(*button)))
            {
                input.setGamepadButton(*button, down);
            }
        }
        else
        {
            return makeError(ErrorCode::InvalidArgument, "Unknown input kind");
        }
    }
    m_framesLeft = 600;
    return {};
}

} // namespace rm
#endif
