// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Input/DevelopmentInput.h
//  Description: Injects validated development controls into the normal input snapshot.
// =====================================================================================================================

#pragma once

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Core/Result.h"
#include "Engine/Input/InputState.h"

#include <array>
#include <bitset>
#include <cstdint>
#include <string_view>

namespace rm
{

class DevelopmentInput
{
public:
    // After snapshot rollover, before physical events. A lost client must not hold buttons indefinitely.
    void beginFrame(InputState& input);
    [[nodiscard]] Result<void> apply(InputState& input, std::string_view kind, std::string_view control, float x,
                                     float y);

private:
    void reset(InputState& input);
    void connect(InputState& input);

    uint32_t m_framesLeft = 0;
    std::bitset<enumCount<Key>()> m_keys;
    std::bitset<enumCount<MouseButton>()> m_mouse;
    std::bitset<enumCount<GamepadButton>()> m_buttons;
    std::bitset<enumCount<GamepadAxis>()> m_axes;
    std::array<float, enumCount<GamepadAxis>()> m_previous{};
    std::array<float, enumCount<GamepadAxis>()> m_values{};
    bool m_connected = false;
};

} // namespace rm
#endif
