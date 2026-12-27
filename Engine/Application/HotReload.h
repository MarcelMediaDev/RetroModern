// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Application/HotReload.h
//  Description: Coalesces worker notifications for consumption at a frame boundary.
// =====================================================================================================================

#pragma once

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Platform/DirectoryWatch.h"
#include <chrono>
#include <functional>
#include <thread>

namespace rm::detail
{
class ReloadSchedule
{
public:
    using Clock = std::chrono::steady_clock;
    [[nodiscard]] bool ready(Clock::time_point now, bool dirty)
    {
        if (dirty)
        {
            m_pending = true;
            m_deadline = now + std::chrono::milliseconds(150);
        }
        if (!m_pending || now < m_deadline)
        {
            return false;
        }
        m_pending = false;
        return true;
    }

private:
    Clock::time_point m_deadline{};
    bool m_pending = false;
};

class ReloadGate
{
public:
    void automatic(bool enabled) { m_automatic = enabled; }
    [[nodiscard]] bool automatic() const { return m_automatic; }
    void request() { m_manual = true; }
    [[nodiscard]] bool take(bool ready)
    {
        m_pending |= ready;
        if (!m_manual && !(m_pending && m_automatic))
        {
            return false;
        }
        m_pending = false;
        m_manual = false;
        return true;
    }

private:
    bool m_pending = false;
    bool m_manual = false;
    bool m_automatic = true;
};

class HotReload
{
public:
    explicit HotReload(const std::filesystem::path& root)
        : m_worker(watchDirectory, root, std::ref(m_dirty), std::ref(m_unavailable))
    {
    }
    [[nodiscard]] bool ready()
    {
        return gate.take(m_schedule.ready(ReloadSchedule::Clock::now(), m_dirty.exchange(false)));
    }
    ReloadGate gate;
    [[nodiscard]] bool unavailable() const { return m_unavailable.load(); }

private:
    ReloadSchedule m_schedule;
    std::atomic<bool> m_dirty{false};
    std::atomic<bool> m_unavailable{false};
    // Destroy first so the worker joins before its notification flags disappear.
    std::jthread m_worker;
};
} // namespace rm::detail
#endif
