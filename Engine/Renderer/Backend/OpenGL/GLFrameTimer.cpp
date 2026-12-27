// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLFrameTimer.cpp
//  Description: Timestamp query ring and per-pass GPU time.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLFrameTimer.h"

#include <format>

namespace rm::gl
{

namespace
{

constexpr double kNanosecondsPerMillisecond = 1.0e6;

} // namespace

GLFrameTimer GLFrameTimer::create()
{
    GLFrameTimer timer;
    for (std::size_t slot = 0; slot < kFrameSlots; ++slot)
    {
        std::array<GLuint, kTimestampsPerFrame> ids{};
        glCreateQueries(GL_TIMESTAMP, static_cast<GLsizei>(ids.size()), ids.data());
        for (std::size_t index = 0; index < ids.size(); ++index)
        {
            timer.m_queries[slot][index] = GLQuery(ids[index]);
            setObjectLabel(GL_QUERY, ids[index], std::format("Frame timer {}.{}", slot, index));
        }
    }
    return timer;
}

void GLFrameTimer::beginFrame()
{
    m_fresh = false;
    m_slot = (m_slot + 1) % kFrameSlots;
    if (m_pending[m_slot])
    {
        readSlot(m_slot);
    }
    glQueryCounter(m_queries[m_slot][0].id(), GL_TIMESTAMP);
    m_pending[m_slot] = true;
}

void GLFrameTimer::endPass(RenderPass pass)
{
    glQueryCounter(m_queries[m_slot][static_cast<std::size_t>(pass) + 1].id(), GL_TIMESTAMP);
}

void GLFrameTimer::readSlot(std::size_t slot)
{
    std::array<GLQuery, kTimestampsPerFrame>& queries = m_queries[slot];
    // Timestamps finish in order, so the last one being available means all are.
    GLint available = 0;
    glGetQueryObjectiv(queries.back().id(), GL_QUERY_RESULT_AVAILABLE, &available);
    if (available == 0)
    {
        return; // Keep the previous measurement rather than wait; this slot is overwritten.
    }
    std::array<GLuint64, kTimestampsPerFrame> times{};
    for (std::size_t index = 0; index < queries.size(); ++index)
    {
        glGetQueryObjectui64v(queries[index].id(), GL_QUERY_RESULT, &times[index]);
    }
    for (std::size_t pass = 0; pass < kRenderPassCount; ++pass)
    {
        m_passMilliseconds[pass] =
            static_cast<float>(static_cast<double>(times[pass + 1] - times[pass]) / kNanosecondsPerMillisecond);
    }
    m_fresh = true;
    m_frameMilliseconds =
        static_cast<float>(static_cast<double>(times.back() - times.front()) / kNanosecondsPerMillisecond);
}

} // namespace rm::gl
