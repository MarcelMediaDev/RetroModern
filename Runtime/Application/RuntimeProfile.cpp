// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Runtime/Application/RuntimeProfile.cpp
//  Description: Collects runtime timings and writes playtest reports after recording.
// =====================================================================================================================

#include "Runtime/Application/RuntimeProfile.h"

#include "Engine/Core/FileSystem.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <numeric>

namespace rm
{

RuntimeProfile::RuntimeProfile(uint32_t capacity)
    : m_limit(std::clamp(capacity, 1u, kLimit))
{
    m_frames.reserve(m_limit);
}

void RuntimeProfile::record(const FrameView& frame, const RendererStats& stats, const RuntimeWork& work,
                            std::string_view scene, float total, float readback, float present)
{
    if (full())
        return;
    if (m_scenes.empty() || m_scenes.back() != scene)
        m_scenes.emplace_back(scene);
    m_frames.push_back({static_cast<uint32_t>(m_scenes.size() - 1), frame.settings.elapsedSeconds, total, readback,
                        present, work, stats, static_cast<uint32_t>(frame.draws.size()),
                        static_cast<uint32_t>(frame.lights.size()), static_cast<uint32_t>(frame.ui.size()), frame.width,
                        frame.height});
}

Result<void> RuntimeProfile::write(const std::filesystem::path& base, const RendererInfo& gpu) const
{
    if (m_frames.empty())
        return makeError(ErrorCode::InvalidArgument, "No frames captured");
    std::string csv =
        "frame,scene_id,scene_s,frame_ms,fixed_steps,scripts_ms,physics_ms,audio_ms,geometry_ms,scene_build_ms,"
        "ui_ms,transition_ms,renderer_cpu_ms,readback_ms,present_ms,gpu_ms,shadow_gpu_ms,opaque_gpu_ms,"
        "sky_gpu_ms,windows_grid_gpu_ms,post_gpu_ms,scale_ui_gpu_ms,prepare_cpu_ms,shadows_cpu_ms,"
        "scene_cpu_ms,finish_cpu_ms,candidates,culled,draw_calls,triangles,shadow_maps,"
        "lights,ui_quads,texture_bytes,buffer_bytes,internal_w,internal_h,output_w,output_h\n";
    static_assert(kRenderPassCount == 6);
    std::string report = std::format(
        "RetroModern runtime profile\n{} / {} / {}\n"
        "Frame times include readback and presentation. GPU timings are delayed and may overlap CPU work.\n"
        "Readback includes GPU waits. Zero GPU time means no sample yet. Culling counts camera rejects only.\n"
        "Transition time includes scene imports and initial update. Timings in ms, scene clocks in seconds.\n\n",
        gpu.vendor, gpu.device, gpu.version);
    std::vector<size_t> order(m_frames.size());
    std::iota(order.begin(), order.end(), size_t{0});
    for (size_t i : order)
    {
        const auto& f = m_frames[i];
        const auto& w = f.work;
        const auto& r = f.render;
        std::format_to(
            std::back_inserter(csv),
            "{},{},{:.4f},{:.4f},{},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f},{:.4f}",
            i + 1, f.sceneIndex, f.sceneSeconds, f.frameMs, w.steps, w.scripts, w.physics, w.audio, w.geometry, w.scene,
            w.ui, w.load, r.cpuMilliseconds, f.readbackMs, f.presentMs, r.gpuMilliseconds);
        for (float value : r.passGpuMilliseconds)
            std::format_to(std::back_inserter(csv), ",{:.4f}", value);
        std::format_to(std::back_inserter(csv), ",{:.4f},{:.4f},{:.4f},{:.4f}", r.prepareMilliseconds,
                       r.shadowMilliseconds, r.sceneMilliseconds, r.finishMilliseconds);
        std::format_to(std::back_inserter(csv), ",{},{},{},{},{},{},{},{},{},{},{},{},{}\n", f.candidates,
                       r.culledDraws, r.drawCalls, r.triangles, r.shadowMapPasses, f.lights, f.quads, r.textureBytes,
                       r.bufferBytes, r.internalWidth, r.internalHeight, f.width, f.height);
    }
    const auto summarize = [&](size_t first, size_t end, std::string_view label)
    {
        const auto count = end - first;
        double total = 0;
        size_t slow = 0, verySlow = 0;
        uint64_t culled = 0, candidates = 0;
        for (size_t i = first; i < end; ++i)
        {
            const auto& f = m_frames[i];
            total += f.frameMs;
            if (f.frameMs > 1000.0f / 60)
                ++slow;
            if (f.frameMs > 1000.0f / 30)
                ++verySlow;
            culled += f.render.culledDraws;
            candidates += f.candidates;
        }
        std::sort(order.begin() + first, order.begin() + end,
                  [&](size_t a, size_t b) { return m_frames[a].frameMs < m_frames[b].frameMs; });
        const auto percentile = [&](size_t p) { return m_frames[order[first + (p * count - 1) / 100]].frameMs; };
        std::format_to(std::back_inserter(report),
                       "{} | {} frames | {:.1f} FPS | median {:.2f} | p95 {:.2f} | p99 {:.2f} | worst {:.2f}\n"
                       "Over 16.67 ms: {}   Over 33.33 ms: {}   Culled: {} / {} candidates\n",
                       label, count, total > 0 ? 1000.0 * count / total : 0.0, percentile(50), percentile(95),
                       percentile(99), percentile(100), slow, verySlow, culled, candidates);
        for (size_t j = 0; j < std::min<size_t>(count, 5); ++j)
        {
            const auto index = order[end - 1 - j];
            const auto& f = m_frames[index];
            const auto& w = f.work;
            std::format_to(
                std::back_inserter(report),
                "  #{} {} @ {:.3f}s  {:.2f} ms | load {:.2f} script {:.2f} physics {:.2f} audio {:.2f} geometry {:.2f} "
                "build {:.2f} UI {:.2f} render {:.2f} readback {:.2f} present {:.2f} | GPU {:.2f} | {}x{}\n",
                index + 1, m_scenes[f.sceneIndex], f.sceneSeconds, f.frameMs, w.load, w.scripts, w.physics, w.audio,
                w.geometry, w.scene, w.ui, f.render.cpuMilliseconds, f.readbackMs, f.presentMs,
                f.render.gpuMilliseconds, f.render.internalWidth, f.render.internalHeight);
        }
        report += '\n';
    };
    size_t start = 0;
    for (size_t i = 0; i < m_scenes.size(); ++i)
    {
        size_t end = start + 1;
        while (end < m_frames.size() && m_frames[end].sceneIndex == i)
            ++end;
        summarize(start, end, std::format("Scene {} - {}", i, m_scenes[i]));
        start = end;
    }
    summarize(0, m_frames.size(), "Overall");
    if (auto result = writeTextFileAtomically(std::filesystem::path(base) += ".csv", csv); !result)
        return result;
    return writeTextFileAtomically(std::filesystem::path(base) += ".txt", report);
}

} // namespace rm
