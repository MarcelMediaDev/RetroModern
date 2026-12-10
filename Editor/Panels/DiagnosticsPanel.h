// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/DiagnosticsPanel.h
//  Description: Diagnostics: frame time with a history graph, the renderer's statistics and GPU, and scene counts.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"

#include <array>
#include <cstddef>

namespace rm
{
class Renderer;
}

namespace rm::editor
{

struct EditorContext;

class DiagnosticsPanel final : public IEditorPanel
{
public:
    DiagnosticsPanel(const Renderer& renderer, const EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "diagnostics"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    static constexpr std::size_t kHistoryLength = 240;

    const Renderer& m_renderer;
    const EditorContext& m_context;
    std::array<float, kHistoryLength> m_frameMilliseconds{}; // a ring, oldest at m_historyNext
    std::size_t m_historyNext = 0;
};

} // namespace rm::editor
