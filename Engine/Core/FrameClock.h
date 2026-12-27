// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FrameClock.h
//  Description: Frame timing: FrameClock measures per-frame delta and total elapsed time, and
//               FixedStepAccumulator converts variable frame time into a whole number of fixed simulation steps.
// =====================================================================================================================

#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

namespace rm
{

class FrameClock
{
public:
    using Clock = std::chrono::steady_clock;

    // Deltas above this (breakpoints, window drags, hitches) are clamped so simulations stay stable.
    static constexpr float kMaxDeltaSeconds = 0.25f;

    // Advances the clock to `now` and returns the clamped frame delta in seconds. The first tick returns 0.
    float tick(Clock::time_point now = Clock::now());

    // Exclude a synchronous scene load from the next tick. No frame is consumed and the current
    // frame's measurements remain intact. Count the first render from the instant playback began.
    void resumeAt(Clock::time_point ready)
    {
        if (m_lastTick && ready > *m_lastTick)
            m_lastTick = ready;
    }

    [[nodiscard]] float deltaSeconds() const { return m_deltaSeconds; }
    [[nodiscard]] double elapsedSeconds() const { return m_elapsedSeconds; }
    [[nodiscard]] uint64_t frameIndex() const { return m_frameIndex; }

private:
    std::optional<Clock::time_point> m_lastTick;
    float m_deltaSeconds = 0.0f;
    double m_elapsedSeconds = 0.0;
    uint64_t m_frameIndex = 0;
};

class FixedStepAccumulator
{
public:
    explicit FixedStepAccumulator(double stepSeconds = 1.0 / 60.0, uint32_t maxStepsPerFrame = 8);

    // Adds frame time and returns how many fixed steps to run this frame. If more than maxStepsPerFrame are due,
    // the excess time is dropped so a slow frame cannot cause an ever-growing backlog.
    [[nodiscard]] uint32_t advance(double frameSeconds);

    [[nodiscard]] double stepSeconds() const { return m_stepSeconds; }

    // Fraction of a step left in the accumulator, in [0, 1). Used to interpolate rendering between fixed steps.
    [[nodiscard]] float interpolationAlpha() const;

private:
    double m_stepSeconds;
    uint32_t m_maxStepsPerFrame;
    double m_accumulator = 0.0;
};

} // namespace rm
