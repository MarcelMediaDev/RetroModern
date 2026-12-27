// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Runtime/Application/RuntimeMonitor.h
//  Description: Live frame timings and in-game performance overlay for the standalone player.
// =====================================================================================================================

#pragma once

#include "Runtime/Application/RuntimeProfile.h"

#include <array>
#include <cstddef>
#include <string_view>
#include <vector>

namespace rm
{

class Renderer;

class RuntimeMonitor
{
public:
    static constexpr float kBudget = 1000.0f / 60;
    enum Cost : std::size_t
    {
        Files,
        Imports,
        Setup,
        Scripts,
        Physics,
        Audio,
        Geometry,
        Scene,
        Interface,
        Prepare,
        Shadows,
        Draw,
        Finish,
        Driver,
        Readback,
        Present,
        Other,
        GpuShadows,
        Opaque,
        Sky,
        Glass,
        Post,
        Upscale,
        Count
    };
    enum RenderStage : std::size_t
    {
        FrameSetup,
        ShadowMaps,
        Solid,
        Atmosphere,
        Transparent,
        PostFx,
        Scale,
        Ui,
        Materials,
        Objects,
        Submit,
        StageCount
    };
    struct Sample
    {
        std::array<char, 25> scene{};
        float seconds = 0;
        float ms = 0;
        float render = 0;
        float gpu = 0;
        bool gpuReady = false;
        std::array<float, Count> cost{};
        std::array<float, StageCount> stages{};
        bool measuredDraws = false;
        bool filtered = false;
        uint32_t materialBinds = 0;
        uint32_t programBinds = 0;
        uint32_t meshDraws = 0;
        [[nodiscard]] float renderRow() const { return cost[Draw] + cost[Shadows] + cost[Finish] + cost[Driver]; }
        uint32_t imported = 0;
        uint32_t draws = 0;
        uint32_t culled = 0;
        uint32_t candidates = 0;
        uint64_t triangles = 0;
        [[nodiscard]] Cost hottest() const;
    };

    explicit RuntimeMonitor(bool filtered = false)
        : m_filtered(filtered)
    {
    }

    void toggle();
    void toggleRenderDetail();
    void toggleSubmission();
    [[nodiscard]] bool filtered() const { return m_filtered; }
    void freeze(bool inspectPeak = false);
    [[nodiscard]] bool visible() const { return m_visible; }
    [[nodiscard]] bool frozen() const { return m_frozen; }
    [[nodiscard]] const Sample& average() const { return m_average; }
    [[nodiscard]] const Sample& peak() const { return m_peak; }
    [[nodiscard]] const Sample& displayed() const { return m_inspectPeak ? m_peak : m_average; }
    void present(const FrameView& frame, const RendererStats& stats, const RuntimeWork& work, std::string_view scene,
                 float total, float readback, float present);
    void draw(FrameView& frame, Renderer& renderer);

private:
    void refresh();
    void buildOverlay(uint32_t width, uint32_t height);

    static constexpr std::size_t kCapacity = 4096;
    std::vector<Sample> m_history;
    std::size_t m_next = 0;
    std::size_t m_size = 0;
    std::size_t m_sinceResume = 0;
    Sample m_average, m_peak;
    std::array<float, 112> m_graph{};
    float m_refreshMs = 0;
    uint32_t m_width = 0, m_height = 0;
    Sample m_previous;
    bool m_filtered = false;
    bool m_detail = false;
    bool m_visible = false;
    bool m_frozen = false;
    bool m_inspectPeak = false;
    std::size_t m_peakBin = 0;
    std::size_t m_heldFrames = 0;
    bool m_dirty = true;
    TextureHandle m_font;
    std::vector<UiQuad> m_shapes, m_text, m_combined;
};

} // namespace rm
