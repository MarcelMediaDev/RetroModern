// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ConsolePanel.h
//  Description: The console: the engine's log messages with filters by severity and text, repeats folded.
// =====================================================================================================================

#pragma once

#include "Editor/Diagnostics/LogBuffer.h"
#include "Editor/Panels/EditorPanel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rm::editor
{

class ConsolePanel final : public IEditorPanel
{
public:
    explicit ConsolePanel(LogBuffer& log);

    [[nodiscard]] std::string_view id() const override { return "console"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    // Severity groups the filter buttons switch: messages (trace, debug, info), warnings, errors (error, fatal).
    enum Group : uint8_t
    {
        kMessages,
        kWarnings,
        kErrors,
        kGroupCount,
    };

    void drawToolbar();
    void refilter();

    LogBuffer& m_log;
    std::vector<LogEntry> m_entries;
    uint64_t m_version = 0;
    std::vector<std::size_t> m_visible; // indices into m_entries that pass the filters
    std::array<bool, kGroupCount> m_showGroup{true, true, true};
    std::array<uint32_t, kGroupCount> m_groupCounts{};
    std::array<char, 128> m_search{};
    bool m_autoScroll = true;
    bool m_filterChanged = true;
};

} // namespace rm::editor
