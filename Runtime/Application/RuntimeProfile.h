// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Runtime/Application/RuntimeProfile.h
//  Description: Bounded per-frame measurements for standalone playtests and offline reporting.
// =====================================================================================================================

#pragma once

#include "Engine/Application/RuntimeWork.h"
#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace rm
{

struct ProfileFrame
{
    uint32_t sceneIndex = 0;
    float sceneSeconds = 0;
    float frameMs = 0;
    float readbackMs = 0;
    float presentMs = 0;
    RuntimeWork work;
    RendererStats render;
    uint32_t candidates = 0;
    uint32_t lights = 0;
    uint32_t quads = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

class RuntimeProfile
{
public:
    // Over nine minutes at 240 Hz. Stop and export when the buffer fills.
    static constexpr uint32_t kLimit = 131072;
    explicit RuntimeProfile(uint32_t capacity = kLimit);
    void record(const FrameView& frame, const RendererStats& stats, const RuntimeWork& work, std::string_view scene,
                float total, float readback, float present);
    [[nodiscard]] bool full() const { return m_frames.size() >= m_limit; }
    [[nodiscard]] std::size_t size() const { return m_frames.size(); }
    [[nodiscard]] const ProfileFrame& last() const { return m_frames.back(); }
    [[nodiscard]] Result<void> write(const std::filesystem::path& base, const RendererInfo& gpu) const;

private:
    uint32_t m_limit;
    std::vector<std::string> m_scenes;
    std::vector<ProfileFrame> m_frames;
};

} // namespace rm
