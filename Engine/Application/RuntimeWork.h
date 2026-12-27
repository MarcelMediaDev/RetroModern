// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-19
//  File:        Engine/Application/RuntimeWork.h
//  Description: Per-frame time spent in each part of a running project world.
// =====================================================================================================================

#pragma once

#include <chrono>
#include <cstdint>

namespace rm
{

struct RuntimeWork
{
    float scripts = 0;
    float physics = 0;
    float audio = 0;
    float geometry = 0;
    float scene = 0;
    float ui = 0;
    float load = 0;
    uint32_t steps = 0;
    // Subsets of load. The remainder covers setup, teardown and the first script update.
    float files = 0;
    float imports = 0;
    uint32_t imported = 0;
};

class RuntimeScope
{
public:
    explicit RuntimeScope(float* target)
        : m_target(target)
    {
        if (target)
            m_begin = Clock::now();
    }
    ~RuntimeScope()
    {
        if (m_target)
            *m_target += std::chrono::duration<float, std::milli>(Clock::now() - m_begin).count();
    }
    RuntimeScope(const RuntimeScope&) = delete;
    RuntimeScope& operator=(const RuntimeScope&) = delete;

private:
    using Clock = std::chrono::steady_clock;
    float* m_target;
    Clock::time_point m_begin;
};

} // namespace rm
