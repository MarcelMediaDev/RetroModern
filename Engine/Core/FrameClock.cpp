// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FrameClock.cpp
//  Description: Implementation of FrameClock and FixedStepAccumulator.
// =====================================================================================================================

#include "Engine/Core/FrameClock.h"

#include "Engine/Core/Assert.h"

#include <algorithm>

namespace rm
{

float FrameClock::tick(Clock::time_point now)
{
    if (m_lastTick.has_value())
    {
        const std::chrono::duration<float> delta = now - *m_lastTick;
        m_deltaSeconds = std::clamp(delta.count(), 0.0f, kMaxDeltaSeconds);
        ++m_frameIndex;
    }
    else
    {
        m_deltaSeconds = 0.0f;
    }
    m_lastTick = now;
    m_elapsedSeconds += m_deltaSeconds;
    return m_deltaSeconds;
}

FixedStepAccumulator::FixedStepAccumulator(double stepSeconds, uint32_t maxStepsPerFrame)
    : m_stepSeconds(stepSeconds)
    , m_maxStepsPerFrame(maxStepsPerFrame)
{
    RM_ASSERT(stepSeconds > 0.0, "Fixed step must be positive");
    RM_ASSERT(maxStepsPerFrame > 0, "At least one fixed step per frame must be allowed");
}

uint32_t FixedStepAccumulator::advance(double frameSeconds)
{
    m_accumulator += std::max(frameSeconds, 0.0);

    uint32_t steps = 0;
    while (m_accumulator >= m_stepSeconds && steps < m_maxStepsPerFrame)
    {
        m_accumulator -= m_stepSeconds;
        ++steps;
    }
    if (m_accumulator >= m_stepSeconds)
    {
        m_accumulator = 0.0;
    }
    return steps;
}

float FixedStepAccumulator::interpolationAlpha() const
{
    return static_cast<float>(m_accumulator / m_stepSeconds);
}

} // namespace rm
