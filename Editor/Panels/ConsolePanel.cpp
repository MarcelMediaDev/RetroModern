// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ConsolePanel.cpp
//  Description: Implementation of the console panel.
// =====================================================================================================================

#include "Editor/Panels/ConsolePanel.h"

#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <format>
#include <string>
#include <string_view>

namespace rm::editor
{

namespace
{

bool containsIgnoringCase(std::string_view text, std::string_view search)
{
    if (search.empty())
    {
        return true;
    }
    const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
    return !std::ranges::search(text, search, {}, lower, lower).empty();
}

ImVec4 levelColor(LogLevel level)
{
    const EditorTheme& theme = defaultTheme();
    switch (level)
    {
    case LogLevel::Trace:
    case LogLevel::Debug:
        return theme.colors.textMuted;
    case LogLevel::Info:
        return theme.colors.text;
    case LogLevel::Warn:
        return theme.colors.warning;
    case LogLevel::Error:
    case LogLevel::Fatal:
        return theme.colors.error;
    }
    return theme.colors.text;
}

} // namespace

ConsolePanel::ConsolePanel(LogBuffer& log)
    : m_log(log)
{
}

const char* ConsolePanel::displayName() const
{
    return panel_names::kConsole;
}

void ConsolePanel::onImGui()
{
    if (m_log.copyIfChanged(m_entries, m_version) || m_filterChanged)
    {
        refilter();
    }
    drawToolbar();
    ImGui::Separator();

    if (!ImGui::BeginChild("messages", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
    {
        ImGui::EndChild();
        return;
    }
    if (m_visible.empty())
    {
        ImGui::TextColored(defaultTheme().colors.textMuted,
                           m_entries.empty() ? "No messages yet." : "No messages match the filters.");
    }
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(m_visible.size()));
    while (clipper.Step())
    {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
        {
            const LogEntry& entry = m_entries[m_visible[static_cast<std::size_t>(row)]];
            ImGui::PushID(row);
            ImGui::PushStyleColor(ImGuiCol_Text, levelColor(entry.level));
            const std::string line =
                entry.count > 1 ? std::format("{}  [{}] {}  (x{})", entry.time, entry.category, entry.text, entry.count)
                                : std::format("{}  [{}] {}", entry.time, entry.category, entry.text);
            ImGui::TextUnformatted(line.c_str());
            ImGui::PopStyleColor();
            if (ImGui::BeginPopupContextItem("message menu"))
            {
                if (ImGui::MenuItem("Copy"))
                {
                    ImGui::SetClipboardText(entry.text.c_str());
                }
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
    }
    // Follows new messages while scrolled to the bottom.
    if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
    {
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
}

void ConsolePanel::drawToolbar()
{
    if (ImGui::Button("Clear"))
    {
        m_log.clear();
    }
    ImGui::SetItemTooltip("Remove every message from the console. The log file keeps them.");

    constexpr std::array<const char*, kGroupCount> kLabels{"Messages", "Warnings", "Errors"};
    constexpr std::array<const char*, kGroupCount> kTooltips{
        "Show information and debug messages.", "Show warnings: something is wrong but the editor carries on.",
        "Show errors: something failed."};
    for (std::size_t group = 0; group < kGroupCount; ++group)
    {
        ImGui::SameLine();
        const std::string label = std::format("{} {}###group{}", m_groupCounts[group], kLabels[group], group);
        if (ImGui::Checkbox(label.c_str(), &m_showGroup[group]))
        {
            m_filterChanged = true;
        }
        ImGui::SetItemTooltip("%s", kTooltips[group]);
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &m_autoScroll);
    ImGui::SetItemTooltip("Keep showing the newest message while the list is scrolled to the bottom.");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputTextWithHint("##search", "Search", m_search.data(), m_search.size()))
    {
        m_filterChanged = true;
    }
    ImGui::SetItemTooltip("Show only messages whose text or category contains this (ignoring case).");
}

void ConsolePanel::refilter()
{
    m_filterChanged = false;
    m_visible.clear();
    m_groupCounts.fill(0);
    const std::string_view search(m_search.data());
    for (std::size_t index = 0; index < m_entries.size(); ++index)
    {
        const LogEntry& entry = m_entries[index];
        Group group = kMessages;
        switch (entry.level)
        {
        case LogLevel::Trace:
        case LogLevel::Debug:
        case LogLevel::Info:
            group = kMessages;
            break;
        case LogLevel::Warn:
            group = kWarnings;
            break;
        case LogLevel::Error:
        case LogLevel::Fatal:
            group = kErrors;
            break;
        }
        m_groupCounts[group] += entry.count;
        if (m_showGroup[group] &&
            (containsIgnoringCase(entry.text, search) || containsIgnoringCase(entry.category, search)))
        {
            m_visible.push_back(index);
        }
    }
}

} // namespace rm::editor
