// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Tests/Unit/Application/HotReloadTests.cpp
//  Description: Checks frame-boundary scheduling without sleeps or a graphics context.
// =====================================================================================================================

#include "Engine/Application/HotReload.h"

#if defined(RM_ENABLE_ASSERTS)
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Reload batches wait for quiet and consume each burst once", "[application][reload]")
{
    using namespace std::chrono_literals;
    rm::detail::ReloadSchedule schedule;
    auto now = rm::detail::ReloadSchedule::Clock::time_point{};
    CHECK_FALSE(schedule.ready(now, false));
    for (int i = 0; i < 1000; ++i)
    {
        CHECK_FALSE(schedule.ready(now, true));
        CHECK_FALSE(schedule.ready(now + 140ms, true));
        CHECK_FALSE(schedule.ready(now + 289ms, false));
        CHECK(schedule.ready(now + 290ms, false));
        CHECK_FALSE(schedule.ready(now + 291ms, false));
        now += 1s;
    }
}

TEST_CASE("Manual reload retains pending work and consumes a request only once", "[application][reload]")
{
    rm::detail::ReloadGate gate;
    gate.automatic(false);
    CHECK_FALSE(gate.take(true));
    gate.request();
    CHECK(gate.take(false));
    CHECK_FALSE(gate.take(false));
    CHECK_FALSE(gate.take(true));
    gate.automatic(true);
    CHECK(gate.take(false));
    CHECK_FALSE(gate.take(false));
}
#endif
