// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Assert.cpp
//  Description: Assertion failure handler: logs the failed condition with its source location, breaks into the
//               debugger and aborts.
// =====================================================================================================================

#include "Engine/Core/Assert.h"

#include "Engine/Core/Log.h"

#include <cstdlib>

namespace rm::detail
{

void assertFailed(std::string_view condition, std::string_view message, std::source_location location)
{
    RM_LOG_FATAL("Assert", "{}({}): assertion '{}' failed: {}", location.file_name(), location.line(), condition,
                 message);
#if defined(_MSC_VER)
    __debugbreak();
#endif
    std::abort();
}

} // namespace rm::detail
