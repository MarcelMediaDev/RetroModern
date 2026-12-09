// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/Input.h
//  Description: The input service handed to applications and gameplay code: the current InputState plus the
//               InputMap, with shortcuts for querying actions and axes by name.
// =====================================================================================================================

#pragma once

#include "Engine/Input/InputMap.h"
#include "Engine/Input/InputState.h"

#include <string_view>

namespace rm
{

class Input
{
public:
    [[nodiscard]] InputState& state() { return m_state; }
    [[nodiscard]] const InputState& state() const { return m_state; }
    [[nodiscard]] InputMap& map() { return m_map; }
    [[nodiscard]] const InputMap& map() const { return m_map; }

    [[nodiscard]] bool isActionDown(std::string_view action) const { return m_map.isActionDown(m_state, action); }
    [[nodiscard]] bool wasActionPressed(std::string_view action) const
    {
        return m_map.wasActionPressed(m_state, action);
    }
    [[nodiscard]] bool wasActionReleased(std::string_view action) const
    {
        return m_map.wasActionReleased(m_state, action);
    }
    [[nodiscard]] float axisValue(std::string_view axis) const { return m_map.axisValue(m_state, axis); }

private:
    InputState m_state;
    InputMap m_map;
};

} // namespace rm
