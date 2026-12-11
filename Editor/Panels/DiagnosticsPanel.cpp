// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/DiagnosticsPanel.cpp
//  Description: Implementation of the diagnostics panel.
// =====================================================================================================================

#include "Editor/Panels/DiagnosticsPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Panels/ViewFrame.h"
#include "Editor/UI/Dockspace.h"
#include "Engine/Renderer/Renderer.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <format>
#include <string>

namespace rm::editor
{

namespace
{

constexpr double kBytesPerMegabyte = 1024.0 * 1024.0;
constexpr float kGraphHeightInFonts = 3.5f;

const char* passName(RenderPass pass)
{
    switch (pass)
    {
    case RenderPass::Shadows:
        return "Shadow maps";
    case RenderPass::Opaque:
        return "Objects";
    case RenderPass::Sky:
        return "Sky";
    case RenderPass::Grid:
        return "Grid";
    case RenderPass::Post:
        return "Retro colour";
    case RenderPass::Present:
        return "Scaling to the view";
    }
    return "?";
}

// A two-column row: label and value.
void row(const char* label, const std::string& value, const char* tooltip = nullptr)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(label);
    if (tooltip != nullptr)
    {
        ImGui::SetItemTooltip("%s", tooltip);
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(value.c_str());
}

bool beginRows(const char* id)
{
    if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingStretchProp))
    {
        return false;
    }
    ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch, 0.5f);
    ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch, 0.5f);
    return true;
}

void drawViewStats(const char* view, const RendererStats& stats)
{
    if (!ImGui::CollapsingHeader(view, ImGuiTreeNodeFlags_DefaultOpen))
    {
        return;
    }
    ImGui::SetItemTooltip("Measurements of the latest frame of the %s. They stop changing while the view is hidden.",
                          view);
    if (!beginRows(view))
    {
        return;
    }
    row("CPU time", std::format("{:.2f} ms", stats.cpuMilliseconds), "Time spent preparing the frame.");
    row("GPU time", std::format("{:.2f} ms", stats.gpuMilliseconds),
        "Time the graphics card spent drawing, measured a few frames late.");
    for (std::size_t pass = 0; pass < kRenderPassCount; ++pass)
    {
        const std::string label = std::format("    {}", passName(static_cast<RenderPass>(pass)));
        row(label.c_str(), std::format("{:.2f} ms", stats.passGpuMilliseconds[pass]));
    }
    row("Draw calls", std::to_string(stats.drawCalls), "Separate drawing commands, shadow maps included.");
    row("Culled draws", std::to_string(stats.culledDraws), "Objects the Scene View skipped because they are outside the camera's view.");
    row("Triangles", std::to_string(stats.triangles));
    row("Shadow maps", std::to_string(stats.shadowMapPasses), "Shadow maps drawn this frame.");
    ImGui::EndTable();
}

} // namespace

DiagnosticsPanel::DiagnosticsPanel(const Renderer& renderer, const EditorContext& context)
    : m_renderer(renderer)
    , m_context(context)
{
}

const char* DiagnosticsPanel::displayName() const
{
    return panel_names::kDiagnostics;
}

void DiagnosticsPanel::onImGui()
{
    const float frameMilliseconds = ImGui::GetIO().DeltaTime * 1000.0f;
    m_frameMilliseconds[m_historyNext] = frameMilliseconds;
    m_historyNext = (m_historyNext + 1) % kHistoryLength;

    if (ImGui::CollapsingHeader("Frame", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SetItemTooltip("How long each frame of the editor takes, recorded while this panel is shown.");
        const float slowest = *std::ranges::max_element(m_frameMilliseconds);
        const std::string overlay = std::format("{:.2f} ms ({:.0f} fps)", frameMilliseconds,
                                                frameMilliseconds > 0.0f ? 1000.0f / frameMilliseconds : 0.0f);
        ImGui::PlotLines("##frames", m_frameMilliseconds.data(), static_cast<int>(kHistoryLength),
                         static_cast<int>(m_historyNext), overlay.c_str(), 0.0f, std::max(slowest, 1.0f),
                         ImVec2(-FLT_MIN, ImGui::GetFontSize() * kGraphHeightInFonts));
        ImGui::SetItemTooltip("The last %d frames; the top of the graph is the slowest (%.2f ms).",
                              static_cast<int>(kHistoryLength), slowest);
    }

    drawViewStats("Scene View", m_renderer.stats(view_targets::kScene));
    drawViewStats("Game View", m_renderer.stats(view_targets::kGame));
    if (ImGui::CollapsingHeader("Memory", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SetItemTooltip("Graphics memory of everything the renderer created, for both views.");
        if (beginRows("memory"))
        {
            const RendererStats& stats = m_renderer.stats(view_targets::kScene);
            row("Texture memory", std::format("{:.1f} MB", static_cast<double>(stats.textureBytes) / kBytesPerMegabyte),
                "Textures and render targets the renderer created.");
            row("Buffer memory", std::format("{:.1f} MB", static_cast<double>(stats.bufferBytes) / kBytesPerMegabyte),
                "Meshes and other buffers the renderer created.");
            ImGui::EndTable();
        }
    }

    if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (beginRows("scene"))
        {
            row("Objects", std::to_string(m_context.activeScene().objectCount()), "Every object, folders included.");
            ImGui::EndTable();
        }
    }

    if (ImGui::CollapsingHeader("Graphics card"))
    {
        const RendererInfo& info = m_renderer.info();
        if (beginRows("gpu"))
        {
            row("Device", info.device);
            row("Vendor", info.vendor);
            row("OpenGL", info.version);
            ImGui::EndTable();
        }
    }
}

} // namespace rm::editor
