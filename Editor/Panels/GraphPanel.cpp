// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Panels/GraphPanel.cpp
//  Description: Implementation of the visual script editor panel.
// =====================================================================================================================

#include "Editor/Panels/GraphPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Scripting/ScriptInfo.h"
#include "Engine/Scripting/VisualGraphNodes.h"
#include "Engine/Serialization/VisualGraphSerializer.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cstddef>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace rm::editor
{

namespace
{

constexpr std::size_t kMaxUndoSteps = 100;
constexpr std::size_t kMaxTextLength = 256;

} // namespace

GraphPanel::GraphPanel(EditorContext& context)
    : m_context(context)
    , m_canvas([this] { keepForUndo(); })
{
}

const char* GraphPanel::displayName() const
{
    return panel_names::kGraph;
}

void GraphPanel::open(const std::string& script)
{
    if (script == m_script && m_loadError.empty())
    {
        return;
    }
    saveIfDirty();
    const Result<std::filesystem::path> file = resolveScriptPath(m_context.projectRoot, script);
    Result<VisualGraph> loaded = file ? loadGraph(*file) : std::unexpected(file.error());
    m_script = script;
    m_loadError.clear();
    m_undo.clear();
    m_redo.clear();
    m_dirty = false;
    if (!loaded)
    {
        m_loadError = loaded.error().message;
        m_graph = {};
    }
    else
    {
        m_graph = std::move(*loaded);
    }
    check();
    m_canvas.graphReplaced(true);
}

bool GraphPanel::save()
{
    const Result<std::filesystem::path> file = resolveScriptPath(m_context.projectRoot, m_script);
    if (!file)
    {
        RM_LOG_ERROR("Editor", "Could not save the visual script: {}", file.error().message);
        return false;
    }
    if (const Result<void> saved = saveGraph(*file, m_graph); !saved)
    {
        RM_LOG_ERROR("Editor", "Could not save the visual script: {}", saved.error().message);
        return false;
    }
    m_dirty = false;
    return true;
}

bool GraphPanel::saveIfDirty()
{
    return !m_dirty || m_script.empty() || save();
}

void GraphPanel::keepForUndo()
{
    m_undo.push_back(m_graph);
    if (m_undo.size() > kMaxUndoSteps)
    {
        m_undo.erase(m_undo.begin());
    }
    m_redo.clear();
}

void GraphPanel::replaceGraph(VisualGraph graph)
{
    m_graph = std::move(graph);
    m_dirty = true;
    check();
    m_canvas.graphReplaced(false);
}

void GraphPanel::undo()
{
    if (m_undo.empty())
    {
        return;
    }
    m_redo.push_back(m_graph);
    VisualGraph previous = std::move(m_undo.back());
    m_undo.pop_back();
    replaceGraph(std::move(previous));
}

void GraphPanel::redo()
{
    if (m_redo.empty())
    {
        return;
    }
    m_undo.push_back(m_graph);
    VisualGraph next = std::move(m_redo.back());
    m_redo.pop_back();
    replaceGraph(std::move(next));
}

void GraphPanel::handleShortcuts()
{
    if (!m_focused || ImGui::GetIO().WantTextInput)
    {
        return;
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S))
    {
        save();
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
    {
        undo();
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y) ||
        ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z))
    {
        redo();
    }
}

void GraphPanel::onImGui()
{
    m_focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    handleShortcuts();
    if (m_script.empty())
    {
        ImGui::TextColored(defaultTheme().colors.textMuted,
                           "No visual script is open. Pick one in a Script component and press Edit Visual Script, "
                           "or make one with New Visual Script.");
        return;
    }
    drawToolbar();
    if (!m_loadError.empty())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.error);
        ImGui::TextWrapped("%s", m_loadError.c_str());
        ImGui::PopStyleColor();
        return;
    }
    if (ImGui::BeginTabBar("##graph tabs"))
    {
        if (ImGui::BeginTabItem("Graph"))
        {
            drawGraphTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Variables"))
        {
            drawVariablesTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(m_compiled.ok() ? "Lua" : "Problems"))
        {
            drawLuaTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void GraphPanel::drawToolbar()
{
    const std::string name = std::filesystem::path(m_script).filename().string();
    ImGui::TextUnformatted(name.c_str());
    ImGui::SameLine();
    if (m_dirty)
    {
        ImGui::TextColored(defaultTheme().colors.warning, "(unsaved)");
        ImGui::SameLine();
    }
    ImGui::BeginDisabled(!m_dirty || !m_loadError.empty());
    if (ImGui::Button("Save"))
    {
        save();
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Write the graph to its file (Ctrl+S). Playing saves it first.");
    ImGui::SameLine();
    ImGui::BeginDisabled(m_undo.empty());
    if (ImGui::Button("Undo"))
    {
        undo();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(m_redo.empty());
    if (ImGui::Button("Redo"))
    {
        redo();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Show All"))
    {
        m_canvas.showAll();
    }
    ImGui::SameLine();
    ImGui::TextColored(defaultTheme().colors.textMuted, "Right-click the canvas to add a node");
}

void GraphPanel::drawGraphTab()
{
    const float footer = ImGui::GetFrameHeightWithSpacing();
    ImVec2 size = ImGui::GetContentRegionAvail();
    size.y = std::max(size.y - footer, 50.0f);
    const CanvasResult result = m_canvas.draw(m_graph, m_compiled, size);
    if (result.edited)
    {
        check();
    }
    if (result.edited || result.moved)
    {
        m_dirty = true;
    }
    if (m_compiled.ok())
    {
        ImGui::TextColored(defaultTheme().colors.textMuted, "No problems");
        return;
    }
    const GraphProblem& first = m_compiled.problems.front();
    const std::string text = describeProblems(m_graph, {first});
    ImGui::TextColored(defaultTheme().colors.error, "%s%s", text.substr(0, text.find('\n')).c_str(),
                       m_compiled.problems.size() > 1
                           ? std::format("  (+{} more, see Problems)", m_compiled.problems.size() - 1).c_str()
                           : "");
}

void GraphPanel::renameVariable(std::size_t index, const std::string& name)
{
    const std::string old = m_graph.variables[index].name;
    m_graph.variables[index].name = name;
    for (GraphNode& node : m_graph.nodes)
    {
        const NodeKind* kind = findNodeKind(node.kind);
        if (kind == nullptr)
        {
            continue;
        }
        for (const SettingSpec& setting : kind->settings)
        {
            const auto found = node.values.find(setting.name);
            if (setting.type == SettingType::Variable && found != node.values.end() &&
                std::holds_alternative<std::string>(found->second) && std::get<std::string>(found->second) == old)
            {
                found->second = name;
            }
        }
    }
}

void GraphPanel::drawVariablesTab()
{
    ImGui::TextColored(defaultTheme().colors.textMuted,
                       "Variables are the settings of the script: each object that uses it can give its own value.");
    bool changed = false;
    const auto change = [&](bool singleStep)
    {
        if (singleStep || !m_inVariableGesture)
        {
            keepForUndo();
        }
        m_inVariableGesture = !singleStep;
        changed = true;
    };
    const auto endGesture = [&]
    {
        if (ImGui::IsItemDeactivated())
        {
            m_inVariableGesture = false;
        }
    };
    std::optional<std::size_t> removed;
    for (std::size_t index = 0; index < m_graph.variables.size(); ++index)
    {
        GraphVariable& variable = m_graph.variables[index];
        ImGui::PushID(static_cast<int>(index));
        std::array<char, 64> name{};
        std::copy_n(variable.name.begin(), std::min(variable.name.size(), name.size() - 1), name.begin());
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10.0f);
        if (ImGui::InputText("##name", name.data(), name.size()))
        {
            change(false);
            renameVariable(index, name.data());
        }
        endGesture();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0f);
        const int kind = static_cast<int>(variable.value.index());
        if (ImGui::BeginCombo("##type", kind == 0 ? "Number" : (kind == 1 ? "True / False" : "Text")))
        {
            const std::array<std::pair<const char*, GraphValue>, 3> kinds{{{"Number", GraphValue(0.0)},
                                                                           {"True / False", GraphValue(false)},
                                                                           {"Text", GraphValue(std::string())}}};
            for (std::size_t option = 0; option < kinds.size(); ++option)
            {
                if (ImGui::Selectable(kinds[option].first, static_cast<int>(option) == kind) &&
                    static_cast<int>(option) != kind)
                {
                    change(true);
                    variable.value = kinds[option].second;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
        if (double* number = std::get_if<double>(&variable.value))
        {
            double value = *number;
            if (ImGui::DragScalar("##value", ImGuiDataType_Double, &value, 0.05f, nullptr, nullptr, "%.6g"))
            {
                change(false);
                variable.value = value;
            }
            endGesture();
        }
        else if (bool* flag = std::get_if<bool>(&variable.value))
        {
            bool value = *flag;
            if (ImGui::Checkbox("##value", &value))
            {
                change(true);
                variable.value = value;
            }
        }
        else
        {
            std::array<char, kMaxTextLength> text{};
            const std::string& current = std::get<std::string>(variable.value);
            std::copy_n(current.begin(), std::min(current.size(), text.size() - 1), text.begin());
            if (ImGui::InputText("##value", text.data(), text.size()))
            {
                change(false);
                variable.value = std::string(text.data());
            }
            endGesture();
        }
        ImGui::SameLine();
        if (ImGui::Button("Remove"))
        {
            removed = index;
        }
        ImGui::PopID();
    }
    if (removed)
    {
        change(true);
        m_graph.variables.erase(m_graph.variables.begin() + static_cast<std::ptrdiff_t>(*removed));
    }
    if (ImGui::Button("Add Variable"))
    {
        change(true);
        std::string name = "variable";
        for (int number = 2;
             std::ranges::any_of(m_graph.variables, [&](const GraphVariable& other) { return other.name == name; });
             ++number)
        {
            name = std::format("variable{}", number);
        }
        m_graph.variables.push_back({name, 0.0});
    }
    if (changed)
    {
        m_dirty = true;
        check();
    }
}

void GraphPanel::drawLuaTab()
{
    if (!m_compiled.ok())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.error);
        ImGui::TextUnformatted("The graph cannot run until these are fixed:");
        ImGui::PopStyleColor();
        ImGui::TextUnformatted(describeProblems(m_graph, m_compiled.problems).c_str());
        return;
    }
    ImGui::TextColored(defaultTheme().colors.textMuted,
                       "The Lua the graph becomes when the game runs. Error line numbers in the Console are lines of "
                       "this text.");
    ImGui::BeginChild("##lua", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::TextUnformatted(m_compiled.lua.c_str());
    ImGui::EndChild();
}

} // namespace rm::editor
