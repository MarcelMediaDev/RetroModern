// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLFrameTimer.h
//  Description: GPU time per render pass from timestamp queries. Results are read several frames later, only when
//               the GPU has finished them, so measuring never makes the CPU wait.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/RenderTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace rm::gl
{

class GLFrameTimer
{
public:
    [[nodiscard]] static GLFrameTimer create();

    // Reads the oldest frame's results if the GPU has finished them, then starts timing a new frame.
    void beginFrame();
    // Marks the end of `pass`. Call once per pass in RenderPass order, also for passes that drew nothing.
    void endPass(RenderPass pass);

    // Latest finished measurement; zero until one exists.
    [[nodiscard]] uint32_t sampleLag() const { return m_fresh ? static_cast<uint32_t>(kFrameSlots) : 0; }
    [[nodiscard]] float frameMilliseconds() const { return m_frameMilliseconds; }
    [[nodiscard]] const std::array<float, kRenderPassCount>& passMilliseconds() const { return m_passMilliseconds; }

private:
    // Frames in flight before a slot is reused; results are normally ready long before.
    static constexpr std::size_t kFrameSlots = 4;
    // A start timestamp plus one per pass.
    static constexpr std::size_t kTimestampsPerFrame = kRenderPassCount + 1;

    void readSlot(std::size_t slot);

    std::array<std::array<GLQuery, kTimestampsPerFrame>, kFrameSlots> m_queries;
    std::array<bool, kFrameSlots> m_pending{};
    std::size_t m_slot = 0;
    bool m_fresh = false;
    float m_frameMilliseconds = 0.0f;
    std::array<float, kRenderPassCount> m_passMilliseconds{};
};

} // namespace rm::gl
