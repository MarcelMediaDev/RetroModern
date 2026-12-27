// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Runtime/Application/RuntimeMonitor.cpp
//  Description: Live frame timings and in-game performance overlay for the standalone player.
// =====================================================================================================================

#include "Runtime/Application/RuntimeMonitor.h"

#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/UI/UiFont.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numeric>
#include <utility>

namespace rm
{
namespace
{

constexpr std::array<std::string_view, RuntimeMonitor::Count> kLabels{
    "Scene file", "Asset import", "Scene setup",  "Scripts",     "Physics",     "Audio",
    "Geometry",   "Scene build",  "UI",           "Cull + sort", "Shadow CPU",  "Draw CPU",
    "Finish CPU", "Render setup", "GPU readback", "Present",     "Other CPU",   "GPU shadows",
    "GPU opaque", "GPU sky",      "GPU glass",    "GPU post",    "GPU scale/UI"};

constexpr float kHistoryMs = 6000.0f;
constexpr float kRefreshMs = 150.0f;
constexpr float kAverageMs = 450.0f;

} // namespace

RuntimeMonitor::Cost RuntimeMonitor::Sample::hottest() const
{
    // Readback includes time waiting for the GPU. Prefer the measured pass when it accounts
    // for most of that wait. Neither GPU time nor its passes are added to the wall clock.
    const auto cpu = std::max_element(cost.begin(), cost.begin() + GpuShadows);
    const auto pass = std::max_element(cost.begin() + GpuShadows, cost.end());
    const bool waiting = cpu == cost.begin() + Readback || cpu == cost.begin() + Present;
    const auto top = gpuReady && (*pass > *cpu || (waiting && gpu >= *cpu * .8f && *pass > 0)) ? pass : cpu;
    return static_cast<Cost>(top - cost.begin());
}

void RuntimeMonitor::toggle()
{
    m_visible = !m_visible;
    m_detail = false;
    m_previous = {};
    m_frozen = m_inspectPeak = false;
    m_refreshMs = 0;
    m_heldFrames = 0;
    m_size = m_next = m_sinceResume = 0;
    m_average = m_peak = {};
    m_graph.fill(0);
    m_dirty = true;
    if (m_visible)
        m_history.resize(kCapacity);
}

void RuntimeMonitor::toggleRenderDetail()
{
    if (!m_visible)
        toggle();
    m_detail = !m_detail;
    m_dirty = true;
}

void RuntimeMonitor::toggleSubmission()
{
    if (!m_visible || !m_detail || m_frozen)
        return;

    m_previous = m_average;
    m_filtered = !m_filtered;
    m_dirty = true;
}

void RuntimeMonitor::freeze(bool inspectPeak)
{
    if (!m_visible)
        return;
    if (m_frozen && (!inspectPeak || m_inspectPeak))
    {
        m_frozen = m_inspectPeak = false;
        m_heldFrames = m_sinceResume = 0;
    }
    else
    {
        m_frozen = true;
        m_inspectPeak = inspectPeak;
    }
    refresh();
}

void RuntimeMonitor::present(const FrameView& frame, const RendererStats& r, const RuntimeWork& w,
                             std::string_view scene, float total, float readback, float swap)
{
    if (!m_visible)
        return;

    // While the display is held, delayed timestamps may still complete the frozen samples.
    const auto lag = r.gpuSampleLag > m_heldFrames ? r.gpuSampleLag - m_heldFrames : 0;
    if (lag > 0 && lag <= m_sinceResume && lag < kCapacity)
    {
        auto& measured = m_history[(m_next + kCapacity - lag) % kCapacity];
        measured.gpu = r.gpuMilliseconds;
        measured.gpuReady = true;
        static_assert(Count - GpuShadows == kRenderPassCount);
        std::ranges::copy(r.passGpuMilliseconds, measured.cost.begin() + GpuShadows);
        if (m_frozen)
            refresh();
    }
    if (m_frozen)
    {
        ++m_heldFrames;
        return;
    }

    auto& s = m_history[m_next];
    s = {};
    std::copy_n(scene.data(), std::min(scene.size(), s.scene.size() - 1), s.scene.data());
    s.seconds = frame.settings.elapsedSeconds;
    s.ms = total;
    s.render = r.cpuMilliseconds;
    s.candidates = static_cast<uint32_t>(frame.draws.size());
    s.culled = r.culledDraws;
    s.imported = w.imported;
    s.draws = r.drawCalls;
    s.triangles = r.triangles;
    const float renderSetup = std::max(0.0f, s.render - r.prepareMilliseconds - r.shadowMilliseconds -
                                                 r.sceneMilliseconds - r.finishMilliseconds);
    s.cost = {w.files,
              w.imports,
              std::max(0.0f, w.load - w.files - w.imports),
              w.scripts,
              w.physics,
              w.audio,
              w.geometry,
              w.scene,
              w.ui,
              r.prepareMilliseconds,
              r.shadowMilliseconds,
              r.sceneMilliseconds,
              r.finishMilliseconds,
              renderSetup,
              readback,
              swap};
    const auto& detail = r.cpuDetail;
    s.stages = {renderSetup,          r.shadowMilliseconds, detail.opaqueMs,  detail.skyMs,
                detail.transparentMs, detail.postMs,        detail.upscaleMs, detail.uiMs,
                detail.materialMs,    detail.objectMs,      detail.submitMs};
    s.measuredDraws = detail.measuredDraws;
    s.filtered = frame.filterTriangles;
    if (m_previous.scene != s.scene)
        m_previous = {};
    s.materialBinds = detail.materialBinds;
    s.programBinds = detail.programBinds;
    s.meshDraws = detail.meshDraws;
    s.cost[Other] = std::max(0.0f, total - std::accumulate(s.cost.begin(), s.cost.begin() + Other, 0.0f));
    m_next = (m_next + 1) % kCapacity;
    m_size = std::min(m_size + 1, kCapacity);
    ++m_sinceResume;
    m_refreshMs += total;
    if (m_refreshMs >= kRefreshMs || m_average.scene != s.scene || m_average.measuredDraws != s.measuredDraws ||
        m_average.filtered != s.filtered || w.load > 0 || total > m_peak.ms + kBudget)
        refresh();
}

void RuntimeMonitor::refresh()
{
    m_refreshMs = 0;
    m_dirty = true;
    m_graph.fill(0);
    m_average = m_peak = {};
    if (!m_size)
        return;
    auto& mean = m_average;
    mean = m_history[(m_next + kCapacity - 1) % kCapacity];
    mean.cost.fill(0);
    mean.stages.fill(0);
    mean.ms = mean.gpu = mean.render = 0;
    float age = 0, frames = 0, gpuSamples = 0;
    bool recent = true;
    for (std::size_t i = 0; i < m_size && age < kHistoryMs; ++i)
    {
        const auto& s = m_history[(m_next + kCapacity - 1 - i) % kCapacity];
        const auto bin = std::min(m_graph.size() - 1,
                                  static_cast<std::size_t>(age * static_cast<float>(m_graph.size()) / kHistoryMs));
        m_graph[bin] = std::max(m_graph[bin], s.ms);
        if (s.ms > m_peak.ms)
        {
            m_peak = s;
            m_peakBin = bin;
        }
        recent = recent && age < kAverageMs && s.scene == mean.scene && s.measuredDraws == mean.measuredDraws &&
                 s.filtered == mean.filtered;
        if (recent)
        {
            ++frames;
            mean.ms += s.ms;
            mean.render += s.render;
            if (s.gpuReady)
            {
                ++gpuSamples;
                mean.gpu += s.gpu;
            }
            for (std::size_t j = 0; j < Count; ++j)
                mean.cost[j] += s.cost[j];
            for (std::size_t j = 0; j < StageCount; ++j)
                mean.stages[j] += s.stages[j];
        }
        age += s.ms;
    }
    for (auto& stage : mean.stages)
        stage /= frames;
    mean.ms /= frames;
    mean.render /= frames;
    mean.gpuReady = gpuSamples > 0;
    mean.gpu /= std::max(1.0f, gpuSamples);
    for (std::size_t j = 0; j < Count; ++j)
        mean.cost[j] /= j < GpuShadows ? frames : std::max(1.0f, gpuSamples);
}

void RuntimeMonitor::draw(FrameView& frame, Renderer& renderer)
{
    // Hiding the monitor leaves the selected path active for this session.
    frame.filterTriangles = m_filtered;
    if (!m_visible || !frame.width || !frame.height)
        return;
    if (!m_font.isValid())
    {
        auto atlas = renderer.createTexture(pixelFont().atlas);
        if (!atlas)
        {
            RM_LOG_ERROR("Runtime", "Cannot draw performance monitor: {}", atlas.error().message);
            toggle();
            return;
        }
        m_font = *atlas;
    }
    if (m_dirty || m_width != frame.width || m_height != frame.height)
        buildOverlay(frame.width, frame.height);

    // Preserve authored UI and batch the overlay into a solid pass and a single font atlas.
    m_combined.clear();
    m_combined.reserve(frame.ui.size() + 1024);
    m_combined.insert(m_combined.end(), frame.ui.begin(), frame.ui.end());
    m_combined.insert(m_combined.end(), m_shapes.begin(), m_shapes.end());
    m_combined.insert(m_combined.end(), m_text.begin(), m_text.end());
    frame.ui = m_combined;
    frame.measureDraws = m_detail && !m_frozen;
}

void RuntimeMonitor::buildOverlay(uint32_t width, uint32_t height)
{
    m_dirty = false;
    m_width = width;
    m_height = height;
    m_shapes.clear();
    m_text.clear();
    constexpr glm::vec4 ink{.035f, .052f, .089f, .96f}, rail{.12f, .16f, .22f, 1};
    constexpr glm::vec4 white{.96f, .98f, 1, 1}, muted{.64f, .72f, .81f, 1}, mint{.27f, .92f, .76f, 1};
    constexpr glm::vec4 amber{1, .76f, .32f, 1}, red{1, .39f, .35f, 1}, blue{.42f, .75f, 1, 1};
    const auto heat = [&](float ms) { return ms > 2 * kBudget ? red : ms > kBudget ? amber : mint; };
    const float fit = std::min(static_cast<float>(width) / 264, static_cast<float>(height) / 302);
    const float scale = fit < 1 ? fit : std::min(std::floor(fit), width >= 2000 ? 3.0f : width >= 1040 ? 2.0f : 1.0f);
    const auto box = [&](float x, float y, float w, float h, const glm::vec4& color)
    {
        m_shapes.push_back(
            {.position = glm::vec2(x + 8, y + 8) * scale, .size = glm::vec2(w, h) * scale, .color = color});
    };
    const auto& font = pixelFont();
    const auto text = [&](float x, float y, std::string_view msg, glm::vec4 color, float size = 1.0f)
    {
        for (const unsigned char c : msg)
        {
            if (x + 5 * size > 246)
                break;
            const auto* glyph = font.find(c < 32 || c > 126 ? '?' : c);
            if (!glyph)
                continue;
            if (glyph->size.x > 0)
                m_text.push_back({.position = glm::vec2(x + 8, y + 8) * scale,
                                  .size = glyph->size * (scale * size),
                                  .color = color,
                                  .texture = m_font,
                                  .uvTopLeft = glyph->uvTopLeft,
                                  .uvBottomRight = glyph->uvBottomRight});
            x += glyph->advance * size;
        }
    };
    const auto label =
        [&]<typename... Args>(float x, float y, glm::vec4 color, std::format_string<Args...> fmt, Args&&... args)
    {
        std::array<char, 80> buf;
        const auto result = std::format_to_n(buf.data(), buf.size(), fmt, std::forward<Args>(args)...);
        text(x, y, {buf.data(), static_cast<std::size_t>(result.out - buf.data())}, color);
    };

    const auto& s = displayed();
    box(0, 0, 248, 286, ink);
    box(0, 0, 248, 2, m_frozen ? amber : mint);
    box(9, 10, 4, 5, m_frozen ? amber : mint);
    text(17, 9, m_inspectPeak ? "PEAK" : m_frozen ? "HOLD" : "LIVE", m_frozen ? amber : mint);
    label(50, 9, white, "{:.20}", s.scene.data());
    label(180, 9, muted, "{:8.2f}s", s.seconds);

    const float fps = s.ms > 0 ? 1000.0f / s.ms : 0;
    std::array<char, 16> digits;
    const auto formatted = std::format_to_n(digits.data(), digits.size(), "{:.0f}", std::min(fps, 9999.0f));
    text(10, 24, {digits.data(), static_cast<std::size_t>(formatted.out - digits.data())}, heat(s.ms), 2);
    text(62, 30, "FPS", muted);
    label(89, 30, white, "{:.1f} ms", s.ms);
    if (m_detail)
        text(162, 30, s.filtered ? "F3  FILTERED" : "F3  DIRECT", s.filtered ? mint : blue);
    else
        text(163, 30, "60 FPS TARGET", muted);
    text(10, 272, m_detail ? "F4 Main" : "F4 Render", muted);
    text(77, 272, m_inspectPeak ? "F6 Live" : "F6 Peak", muted);
    text(136, 272, m_frozen ? "F7 Live" : "F7 Hold", muted);
    text(195, 272, "F8 Hide", muted);
    if (m_detail)
    {
        constexpr std::array<std::string_view, StageCount> names{"Frame setup", "Shadows",    "Opaque",     "Sky",
                                                                 "Glass/grid",  "Post FX",    "Upscale",    "UI + end",
                                                                 "Material",    "Mesh + UBO", "Draw submit"};
        const auto& t = s.stages;
        const float total = s.renderRow();
        const auto largest = std::max_element(t.begin(), t.begin() + Materials);
        const auto bar = [&](std::size_t i, float y, bool highlight)
        {
            const float share = total > 0 ? std::clamp(t[i] / total, 0.0f, 1.0f) : 0.0f;
            const auto& color = highlight ? amber : i < Materials ? blue : mint;
            text(10, y, names[i], highlight ? amber : white);
            box(83, y + 1, 78, 5, rail);
            if (share > 0)
                box(83, y + 1, std::max(1.0f, std::round(share * 78)), 5, color);
            label(166, y, color, "{:6.2f} {:3.0f}%", t[i], share * 100);
        };
        box(8, 45, 232, 17, rail);
        label(12, 50, blue, "RENDER CPU   {:.2f} ms", total);
        text(184, 50, "ms     %", muted);
        for (std::size_t i = 0; i < Materials; ++i)
            bar(i, 67 + 11 * static_cast<float>(i), t[i] > 0 && largest == t.begin() + i);
        box(8, 157, 232, 16, rail);
        text(12, 162, "INSIDE OPAQUE + GLASS", mint);
        if (s.measuredDraws)
        {
            for (std::size_t i = Materials; i < StageCount; ++i)
                bar(i, 178 + 11 * static_cast<float>(i - Materials), false);
            label(10, 214, muted, "{} draws  {:.1f}k tri  {} mats", s.meshDraws,
                  static_cast<double>(s.triangles) * .001, s.materialBinds);
        }
        else
            text(10, 184, m_frozen ? "Resume for draw timings" : "Sampling draw calls...", muted);
        box(10, 227, 228, 1, rail);
        label(10, 233, muted, "Cull/sort {:.2f}   Readback {:.2f}", s.cost[Prepare], s.cost[Readback]);
        if (s.gpuReady)
            label(10, 245, muted, "GPU {:.2f} ms    Present {:.2f}", s.gpu, s.cost[Present]);
        else
            label(10, 245, muted, "GPU --         Present {:.2f}", s.cost[Present]);
        if (m_previous.measuredDraws && s.filtered != m_previous.filtered && s.scene == m_previous.scene)
            label(10, 257, amber, "Prev {}  {:.1f} ms  submit {:.2f}", m_previous.filtered ? "FLT" : "DIR",
                  m_previous.ms, m_previous.stages[Submit]);
        else
            text(10, 257, m_frozen ? "CPU timings include driver waits" : "F3  Test triangle filtering", muted);
        return;
    }
    box(10, 46, 228, 36, rail);
    for (std::size_t i = 0; i < m_graph.size(); ++i)
    {
        const auto ms = m_graph[i];
        if (ms > 0)
        {
            const float h = std::clamp(std::round(ms * 0.54f), 1.0f, 36.0f);
            box(234 - 2 * static_cast<float>(i), 82 - h, 2, h, m_inspectPeak && i == m_peakBin ? white : heat(ms));
        }
    }
    box(10, 73, 228, 1, {.96f, .97f, 1, .7f});
    text(10, 86, "-6s", muted);
    text(74, 86, "16.7 ms budget", muted);
    text(219, 86, "now", muted);

    const auto hot = s.hottest();
    label(10, 101, heat(s.ms), "TOP  {}  {:.1f} ms", kLabels[hot], s.cost[hot]);
    box(10, 114, 228, 1, rail);
    label(10, 120, blue, "CPU {:6.1f} ms", s.ms - s.cost[Readback] - s.cost[Present]);
    if (s.gpuReady)
        label(130, 120, mint, "GPU {:6.1f} ms", s.gpu);
    else
        text(130, 120, m_frozen ? "GPU unavailable" : "GPU pending", muted);
    const auto row = [&](float x, float y, std::string_view name, float cost, bool available = true)
    {
        text(x, y, name, muted);
        if (available)
            label(x + 66, y, cost > kBudget ? heat(cost) : white, "{:6.1f}", cost);
        else
            text(x + 90, y, "--", muted);
    };
    const auto& c = s.cost;
    row(10, 132, "Lua", c[Scripts]);
    row(10, 143, "Physics", c[Physics]);
    row(10, 154, "Build + UI", c[Geometry] + c[Scene] + c[Interface]);
    row(10, 165, "Cull/sort", c[Prepare]);
    row(10, 176, "Render", s.renderRow());
    row(10, 187, "Load", c[Files] + c[Imports] + c[Setup]);
    row(10, 198, "Audio", c[Audio]);
    row(130, 132, "Opaque", c[Opaque], s.gpuReady);
    row(130, 143, "Shadows", c[GpuShadows], s.gpuReady);
    row(130, 154, "Sky/glass", c[Sky] + c[Glass], s.gpuReady);
    row(130, 165, "Post FX", c[Post], s.gpuReady);
    row(130, 176, "Scale/UI", c[Upscale], s.gpuReady);
    box(130, 185, 108, 1, rail);
    row(130, 188, "Readback", c[Readback]);
    row(130, 199, "Present", c[Present]);
    label(10, 213, muted, "{} draws  {:.0f}k tri  {}/{} cut", s.draws, static_cast<double>(s.triangles) * .001,
          s.culled, s.candidates);

    const auto& p = m_peak;
    const auto worst = p.hottest();
    box(8, 227, 232, 37, rail);
    box(8, 227, 2, 37, heat(p.ms));
    if (m_inspectPeak)
    {
        if (c[Files] + c[Imports] + c[Setup] > 0)
        {
            label(15, 231, white, "File + parse   {:7.1f} ms", c[Files]);
            label(15, 242, white, "Asset import   {:7.1f} ms  ({} new)", c[Imports], s.imported);
            label(15, 253, white, "Scene setup    {:7.1f} ms", c[Setup]);
        }
        else
        {
            label(15, 231, blue, "Render CPU    {:7.1f} ms", s.render);
            label(15, 242, white, "Draw {:.1f}   Shadows {:.1f}", c[Draw], c[Shadows]);
            label(15, 253, white, "Setup {:.1f}  Finish {:.1f}  Other {:.1f}", c[Driver], c[Finish], c[Other]);
        }
    }
    else
    {
        label(15, 231, white, "6s PEAK  {:.1f} ms", p.ms);
        label(15, 242, muted, "{:.20}  {:.2f}s", p.scene.data(), p.seconds);
        if (worst == Imports)
            label(15, 253, heat(p.ms), "Import {} assets  {:.1f} ms", p.imported, p.cost[worst]);
        else
            label(15, 253, heat(p.ms), "{}  {:.1f} ms", kLabels[worst], p.cost[worst]);
    }
}

} // namespace rm
