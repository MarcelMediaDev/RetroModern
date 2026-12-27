// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Serialization/DeveloperBridge.h
//  Description: Bounded development diagnostics and frame-thread command dispatch.
// =====================================================================================================================

#pragma once

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Core/Log.h"
#include "Engine/Input/DevelopmentInput.h"
#include "Engine/Platform/DeveloperPipe.h"

#include <deque>
#include <mutex>
#include <string>

namespace rm
{
class Application;
namespace detail
{
class DeveloperBridge
{
public:
    DeveloperBridge();
    ~DeveloperBridge();
    void beginFrame(InputState& input) { m_simulation.beginFrame(input); }
    void poll(Application& app);
    std::string dispatch(Application& app, std::string_view request);

private:
    struct Entry
    {
        LogLevel level;
        std::string category;
        std::string text;
    };
    std::mutex m_mutex;
    std::deque<Entry> m_logs;
    LogSinkId m_sink;
    DevelopmentInput m_simulation;
    DeveloperPipe m_pipe;
};
} // namespace detail
} // namespace rm
#endif
