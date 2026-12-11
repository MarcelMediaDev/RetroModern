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

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kSideWidth = 0.2f;
constexpr float kInspectorWidth = 0.24f;
constexpr float kBottomHeight = 0.25f;
constexpr float kDiagnosticsWidth = 0.3f;
constexpr float kToolSettingsHeight = 0.3f;
constexpr float kShapesHeight = 0.45f;
constexpr float kTerrainToolSettingsHeight = 0.5f;

constexpr std::array<std::string_view, 8> kWorldBuildingPanels{"hierarchy",     "shapes",    "viewport", "game",
                                                               "tool-settings", "inspector", "console",  "assets"};
constexpr std::array<std::string_view, 7> kTerrainPanels{"hierarchy", "viewport", "game",  "tool-settings",
                                                         "inspector", "console",  "assets"};
constexpr std::array<std::string_view, 4> kPerformancePanels{"viewport", "game", "diagnostics", "console"};

// Hierarchy left, inspector right, the Asset Browser and console below, the Scene View in the middle with the Game
// View as a tab behind it.
void buildWorldBuilding(ImGuiID dockspace)
{
    ImGuiID center = dockspace;
    const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, kSideWidth, nullptr, &center);
    const ImGuiID right =
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, kInspectorWidth / (1.0f - kSideWidth), nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kBottomHeight, nullptr, &center);
    ImGuiID hierarchy = left;
    const ImGuiID shapes = ImGui::DockBuilderSplitNode(hierarchy, ImGuiDir_Down, kShapesHeight, nullptr, &hierarchy);
    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, hierarchy);
    ImGui::DockBuilderDockWindow(panel_names::kShapes, shapes);
    ImGuiID inspector = right;
    const ImGuiID toolSettings =
        ImGui::DockBuilderSplitNode(inspector, ImGuiDir_Up, kToolSettingsHeight, nullptr, &inspector);
    ImGui::DockBuilderDockWindow(panel_names::kToolSettings, toolSettings);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, inspector);
    ImGui::DockBuilderDockWindow(panel_names::kAssets, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kDiagnostics, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
    ImGui::DockBuilderDockWindow(panel_names::kGameView, center);
}

// A wide Scene View for sculpting: the Tool Settings above the inspector on the right (the brush settings are there),
// the hierarchy on the left, the Asset Browser, console and Game View as tabs below.
void buildTerrain(ImGuiID dockspace)
{
    ImGuiID center = dockspace;
    const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, kSideWidth, nullptr, &center);
    const ImGuiID right =
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, kInspectorWidth / (1.0f - kSideWidth), nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kBottomHeight, nullptr, &center);
    ImGuiID inspector = right;
    const ImGuiID toolSettings =
        ImGui::DockBuilderSplitNode(inspector, ImGuiDir_Up, kTerrainToolSettingsHeight, nullptr, &inspector);
    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, left);
    ImGui::DockBuilderDockWindow(panel_names::kToolSettings, toolSettings);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, inspector);
    ImGui::DockBuilderDockWindow(panel_names::kAssets, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
    ImGui::DockBuilderDockWindow(panel_names::kGameView, center);
}

// Diagnostics right (with the hierarchy and inspector as tabs when opened), console below, the Scene View on the left
// of the middle and the Game View on its right, so both can be watched while playing.
void buildPerformance(ImGuiID dockspace)
{
    ImGuiID center = dockspace;
    const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, kDiagnosticsWidth, nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kBottomHeight, nullptr, &center);
    ImGui::DockBuilderDockWindow(panel_names::kDiagnostics, right);
    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, right);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, right);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    const ImGuiID game = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.5f, nullptr, &center);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
    ImGui::DockBuilderDockWindow(panel_names::kGameView, game);
}

constexpr std::array kWorkspaces{
    Workspace{.id = "world-building",
              .name = "World Building",
              .tooltip = "Build scenes: hierarchy, Scene and Game views, inspector and console.",
              .panels = kWorldBuildingPanels,
              .buildLayout = buildWorldBuilding},
    Workspace{.id = "terrain",
              .name = "Terrain",
              .tooltip = "Sculpt and paint terrain: a large Scene View with the brush settings and the inspector "
                         "beside it.",
              .panels = kTerrainPanels,
              .buildLayout = buildTerrain},
    Workspace{.id = "performance",
              .name = "Performance",
              .tooltip = "Find out what makes a scene slow: the Scene and Game views side by side with diagnostics "
                         "and the console.",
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
    // The version changes when the default layouts gain a panel, so older layouts are not loaded and the new default
    // is built instead. Version 3 added the Asset Browser.
    return m_directory / "Layouts" / (std::string(workspace.id) + ".v3.ini");
}

std::filesystem::path WorkspaceManager::panelsFile(const Workspace& workspace) const
{
    // Versioned with the layout: a new default layout also brings the new default panels.
    return m_directory / "Layouts" / (std::string(workspace.id) + ".v3.panels.txt");
}

std::vector<std::string> WorkspaceManager::panelsToOpen()
{
    std::vector<std::string> ids;
    bool saved = false;
    if (!m_directory.empty())
    {
        if (const Result<std::string> text = readTextFile(panelsFile(current())))
        {
            saved = true;
            std::string_view rest = *text;
            while (!rest.empty())
            {
                const std::size_t end = std::min(rest.find('\n'), rest.size());
                std::string_view line = rest.substr(0, end);
                rest.remove_prefix(std::min(end + 1, rest.size()));
                if (line.ends_with('\r'))
                {
                    line.remove_suffix(1);
                }
                if (!line.empty())
                {
                    ids.emplace_back(line);
                }
            }
        }
    }
    if (!saved)
    {
        ids.assign(current().panels.begin(), current().panels.end());
    }
    m_rememberedPanels.clear();
    for (const std::string& id : ids)
    {
        m_rememberedPanels += id + '\n';
    }
    return ids;
}

void WorkspaceManager::rememberPanels(std::span<const std::string_view> open)
{
    if (m_directory.empty())
    {
        return;
    }
    std::string text;
    for (const std::string_view id : open)
    {
        text += std::string(id) + '\n';
    }
    if (text == m_rememberedPanels)
    {
        return;
    }
    if (const Result<void> written = writeTextFileAtomically(panelsFile(current()), text); !written)
    {
        RM_LOG_WARN("Editor", "Cannot save which panels are open: {}", written.error().message);
    }
    m_rememberedPanels = std::move(text); // also after a failure, so the warning is not repeated every frame
}

void WorkspaceManager::saveLayout() const
{
    if (!m_directory.empty())
    {
        ImGui::SaveIniSettingsToDisk(layoutFile(current()).string().c_str());
    }
}

} // namespace rm::editor
