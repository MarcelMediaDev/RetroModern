// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Workspaces.cpp
//  Description: The editor's workspaces with their default layouts, and saving and switching layouts.
// =====================================================================================================================

#include "Editor/UI/Workspaces.h"

#include "Editor/UI/Dockspace.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"

#include <imgui_internal.h>

#include <array>
#include <string>
#include <system_error>

namespace rm::editor
{

namespace
{

constexpr float kSideWidth = 0.2f;
constexpr float kInspectorWidth = 0.24f;
constexpr float kBottomHeight = 0.25f;
constexpr float kDiagnosticsWidth = 0.3f;

constexpr std::array<std::string_view, 4> kWorldBuildingPanels{"hierarchy", "viewport", "inspector", "console"};
constexpr std::array<std::string_view, 3> kPerformancePanels{"viewport", "diagnostics", "console"};

// Hierarchy left, inspector right, console below, viewport in the middle.
void buildWorldBuilding(ImGuiID dockspace)
{
    ImGuiID center = dockspace;
    const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, kSideWidth, nullptr, &center);
    const ImGuiID right =
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, kInspectorWidth / (1.0f - kSideWidth), nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kBottomHeight, nullptr, &center);
    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, left);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, right);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kDiagnostics, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
}

// Diagnostics right (with the hierarchy and inspector as tabs when opened), console below, a large viewport.
void buildPerformance(ImGuiID dockspace)
{
    ImGuiID center = dockspace;
    const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, kDiagnosticsWidth, nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kBottomHeight, nullptr, &center);
    ImGui::DockBuilderDockWindow(panel_names::kDiagnostics, right);
    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, right);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, right);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
}

constexpr std::array kWorkspaces{
    Workspace{.id = "world-building",
              .name = "World Building",
              .tooltip = "Build scenes: hierarchy, viewport, inspector and console.",
              .panels = kWorldBuildingPanels,
              .buildLayout = buildWorldBuilding},
    Workspace{.id = "performance",
              .name = "Performance",
              .tooltip = "Find out what makes a scene slow: a large viewport with diagnostics and the console.",
              .panels = kPerformancePanels,
              .buildLayout = buildPerformance},
};

constexpr const char* kChosenWorkspaceFile = "Workspace.txt";

} // namespace

std::span<const Workspace> workspaces()
{
    return kWorkspaces;
}

void WorkspaceManager::initialize(const std::filesystem::path& directory)
{
    m_directory = directory;
    if (m_directory.empty())
    {
        return;
    }
    std::error_code error;
    std::filesystem::create_directories(m_directory / "Layouts", error);
    if (error)
    {
        RM_LOG_WARN("Editor", "Layouts will not be saved: cannot create {}: {}", (m_directory / "Layouts").string(),
                    error.message());
        m_directory.clear();
        return;
    }
    if (const Result<std::string> chosen = readTextFile(m_directory / kChosenWorkspaceFile))
    {
        for (std::size_t index = 0; index < kWorkspaces.size(); ++index)
        {
            if (kWorkspaces[index].id == *chosen)
            {
                m_current = index;
            }
        }
    }
    if (const std::filesystem::path file = layoutFile(current()); std::filesystem::exists(file, error))
    {
        ImGui::LoadIniSettingsFromDisk(file.string().c_str());
    }
}

const Workspace* WorkspaceManager::beforeFrame()
{
    if (!m_pending)
    {
        return nullptr;
    }
    const std::size_t next = *m_pending;
    m_pending.reset();
    if (next == m_current || next >= kWorkspaces.size())
    {
        return nullptr;
    }
    saveLayout();
    m_current = next;
    // Without a saved layout the cleared dock nodes make the Dockspace build the default one.
    ImGui::ClearIniSettings();
    std::error_code error;
    if (const std::filesystem::path file = layoutFile(current());
        !m_directory.empty() && std::filesystem::exists(file, error))
    {
        ImGui::LoadIniSettingsFromDisk(file.string().c_str());
    }
    save();
    return &current();
}

void WorkspaceManager::afterFrame()
{
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantSaveIniSettings)
    {
        saveLayout();
        io.WantSaveIniSettings = false;
    }
}

void WorkspaceManager::save() const
{
    saveLayout();
    if (m_directory.empty())
    {
        return;
    }
    if (const Result<void> written = writeTextFileAtomically(m_directory / kChosenWorkspaceFile, current().id);
        !written)
    {
        RM_LOG_WARN("Editor", "Cannot save the chosen workspace: {}", written.error().message);
    }
}

std::filesystem::path WorkspaceManager::layoutFile(const Workspace& workspace) const
{
    return m_directory / "Layouts" / (std::string(workspace.id) + ".ini");
}

void WorkspaceManager::saveLayout() const
{
    if (!m_directory.empty())
    {
        ImGui::SaveIniSettingsToDisk(layoutFile(current()).string().c_str());
    }
}

} // namespace rm::editor
