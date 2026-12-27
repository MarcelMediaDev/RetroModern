// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Core/FrameClockTests.cpp
//  Description: Unit tests for FrameClock delta/elapsed tracking and FixedStepAccumulator step counting.
// =====================================================================================================================

#include "Engine/Core/FrameClock.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <chrono>

using namespace std::chrono_literals;

TEST_CASE("FrameClock first tick returns zero, later ticks return elapsed time", "[core][time]")
{
    rm::FrameClock clock;
    const auto start = rm::FrameClock::Clock::time_point{} + 10s;

    CHECK(clock.tick(start) == 0.0f);
    CHECK(clock.frameIndex() == 0);

    CHECK(clock.tick(start + 16ms) == Catch::Approx(0.016f));
    CHECK(clock.tick(start + 48ms) == Catch::Approx(0.032f));
    CHECK(clock.elapsedSeconds() == Catch::Approx(0.048));
    CHECK(clock.frameIndex() == 2);
}

TEST_CASE("FrameClock clamps long frames", "[core][time]")
{
    rm::FrameClock clock;
    const auto start = rm::FrameClock::Clock::time_point{} + 10s;
    clock.tick(start);
    CHECK(clock.tick(start + 5s) == Catch::Approx(rm::FrameClock::kMaxDeltaSeconds));
}

TEST_CASE("Scene load time does not advance the incoming soundtrack or simulation", "[core][time]")
{
    rm::FrameClock clock;
    const auto start = rm::FrameClock::Clock::time_point{} + 10s;
    clock.tick(start);
    clock.tick(start + 16ms);
    const auto ready = start + 16ms + 2400ms;
    clock.resumeAt(ready);
    CHECK(clock.frameIndex() == 1);
    CHECK(clock.elapsedSeconds() == Catch::Approx(0.016));
    CHECK(clock.deltaSeconds() == Catch::Approx(0.016f));
    CHECK(clock.tick(ready + 12ms) == Catch::Approx(0.012f));
    CHECK(clock.elapsedSeconds() == Catch::Approx(0.028));
    CHECK(clock.frameIndex() == 2);

    // A stale timestamp cannot rewind the clock. Short loads need the same treatment as long ones.
    clock.resumeAt(ready);
    CHECK(clock.tick(ready + 28ms) == Catch::Approx(0.016f));
    clock.resumeAt(ready + 65ms);
    CHECK(clock.tick(ready + 72ms) == Catch::Approx(0.007f));
}

TEST_CASE("FixedStepAccumulator runs whole steps and keeps the remainder", "[core][time]")
{
    rm::FixedStepAccumulator fixed(0.01, 8);

    CHECK(fixed.advance(0.025) == 2);
    CHECK(fixed.interpolationAlpha() == Catch::Approx(0.5f).margin(1e-4));
    CHECK(fixed.advance(0.005) == 1);
    CHECK(fixed.interpolationAlpha() == Catch::Approx(0.0f).margin(1e-4));
    CHECK(fixed.advance(0.004) == 0);
}

TEST_CASE("FixedStepAccumulator caps steps per frame and drops the backlog", "[core][time]")
{
    rm::FixedStepAccumulator fixed(0.01, 4);

    CHECK(fixed.advance(1.0) == 4);
    CHECK(fixed.interpolationAlpha() == Catch::Approx(0.0f));
    CHECK(fixed.advance(0.0) == 0);
}
