// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Assert.h
//  Description: RM_ASSERT macro for programmer errors and invariant violations.
//               Active when RM_ENABLE_ASSERTS is defined (Debug and Dev builds).
// =====================================================================================================================

#pragma once

#include <source_location>
#include <string_view>

namespace rm::detail
{

[[noreturn]] void assertFailed(std::string_view condition, std::string_view message, std::source_location location);

} // namespace rm::detail

#if defined(RM_ENABLE_ASSERTS)
#define RM_ASSERT(condition, message)                                                                                  \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(condition)) [[unlikely]]                                                                                 \
        {                                                                                                              \
            ::rm::detail::assertFailed(#condition, message, std::source_location::current());                          \
        }                                                                                                              \
    } while (false)
#else
#define RM_ASSERT(condition, message) ((void)0)
#endif
