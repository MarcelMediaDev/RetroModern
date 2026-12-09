// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/ShaderBindings.h
//  Description: Single source of truth for shader vertex attribute locations (and later uniform-block and
//               texture binding points). Every shader receives these as #defines, e.g. RM_ATTRIB_POSITION.
// =====================================================================================================================

#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace rm::shader_bindings
{

struct Define
{
    std::string_view name;
    uint32_t value;
};

inline constexpr uint32_t kAttribPosition = 0;
inline constexpr uint32_t kAttribColor = 1;

inline constexpr std::array<Define, 2> kDefines = {{
    {"RM_ATTRIB_POSITION", kAttribPosition},
    {"RM_ATTRIB_COLOR", kAttribColor},
}};

} // namespace rm::shader_bindings
