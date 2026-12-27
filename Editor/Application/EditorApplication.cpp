// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Engine/UI/WorldScreens.h"
#include "Editor/Application/EditorApplication.h"
#include "Engine/Application/ProjectWorld.h"

#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Panels/AssetBrowserPanel.h"
#include "Editor/Panels/ConsolePanel.h"
#include "Editor/Panels/DiagnosticsPanel.h"
#include "Editor/Panels/GameViewPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Editor/Panels/ShapesPanel.h"
#include "Editor/Panels/ToolSettingsPanel.h"
#include "Editor/Scene/Arrange.h"
#include "Editor/Scene/Duplicate.h"
#include "Editor/Scene/GeometryAssets.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Tools/BrushTool.h"
#include "Editor/Tools/FaceTool.h"
#include "Editor/Tools/PathTool.h"
#include "Editor/Tools/PlaceTool.h"
#include "Editor/Tools/RepeatTool.h"
#include "Editor/Tools/ResizeTool.h"
#include "Editor/Tools/TerrainTool.h"
#include "Editor/Tools/TransformTools.h"
#include "Editor/UI/Theme.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Serialization/ProjectSerializer.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

#include <algorithm>
#include <array>
#include <format>
#include <memory>
#include <span>
#include <string>
#include <system_error>

namespace rm::editor
{

namespace
{

constexpr const char* kRecentProjectsFile = "RecentProjects.txt";
constexpr const char* kPreferencesFile = "Preferences.txt";
#if !defined(RM_ENABLE_ASSERTS)
constexpr float kAssetCheckSeconds = 0.5f;
#endif

// W, A, S and D walk, Space jumps, Shift sprints and the mouse looks.
PlayerInput playerInputFrom(const InputState& state)
{
    const auto axis = [&state](Key negative, Key positive)
    { return (state.isKeyDown(positive) ? 1.0f : 0.0f) - (state.isKeyDown(negative) ? 1.0f : 0.0f); };
    return PlayerInput{.move = {axis(Key::A, Key::D), axis(Key::S, Key::W)},
                       .look = state.mouseDelta(),
                       .jump = state.isKeyDown(Key::Space),
                       .sprint = state.isKeyDown(Key::LeftShift) || state.isKeyDown(Key::RightShift)};
}

ApplicationDesc editorDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernEditor";
    desc.window.title = "RetroModern Editor";
#if defined(_WIN32)
    desc.window.surfacePresentation = true;
#endif
    desc.window.width = 1600;
    desc.window.height = 900;
    return desc;
}

} // namespace

EditorApplication::EditorApplication()
    : Application(editorDesc())
{
}

Result<void> EditorApplication::onInit()
{
    registerTransformTools(m_context.tools);
    registerPlaceTool(m_context.tools);
    registerResizeTool(m_context.tools);
    registerBrushTool(m_context.tools);
    registerTerrainTool(m_context.tools);
    registerPathTool(m_context.tools);
    registerFaceTool(m_context.tools);
    registerRepeatTool(m_context.tools);
    m_context.tools.setActive("move", m_context);

    if (Result<void> builtins = registerBuiltinResources(renderer(), m_context.resources); !builtins)
    {
        return builtins;
    }
    if (Result<void> showcase = ShowcaseScene::registerResources(renderer(), m_context.resources); !showcase)
    {
        return showcase;
    }

    if (Result<void> ui = m_ui.initialize(window()); !ui)
    {
        return ui;
    }
    platform().setEventHook([this](const void* nativeEvent) { m_ui.processEvent(nativeEvent); });
    m_context.platform = &platform();
    const std::filesystem::path userData = platform().userDataDirectory("Editor");
    m_workspaces.initialize(userData);
    m_recent.load(userData.empty() ? std::filesystem::path() : userData / kRecentProjectsFile);
    m_preferences.load(userData.empty() ? std::filesystem::path() : userData / kPreferencesFile, m_context.gizmo,
                       m_context.place, m_context.guidance, m_context.renderPreset);
    m_context.renderSettings = renderPresets()[m_context.renderPreset].settings();
    m_welcome.emplace(platform(), m_recent);
    if (const std::filesystem::path documents = platform().documentsDirectory(); !documents.empty())
    {
        m_welcome->setDefaultLocation(documents / "RetroModern");
    }

    m_panels.emplace<HierarchyPanel>(m_context);
    m_panels.emplace<ShapesPanel>(renderer(), m_context);
    m_viewport = &m_panels.emplace<ViewportPanel>(renderer(), m_context);
    m_gameView = &m_panels.emplace<GameViewPanel>(renderer());
    m_panels.emplace<ToolSettingsPanel>(m_context);
    m_panels.emplace<InspectorPanel>(m_context);
    m_panels.emplace<ConsolePanel>(m_log);
    m_graph = &m_panels.emplace<GraphPanel>(m_context);
    m_panels.emplace<DiagnosticsPanel>(renderer(), m_context);
    m_panels.emplace<AssetBrowserPanel>(renderer(), m_context);
    m_panels.showOnly(m_workspaces.panelsToOpen());
    return {};
}

void EditorApplication::onShutdown()
{
    m_workspaces.save();
    platform().setEventHook({});
    m_context.platform = nullptr;
    m_graph->shutdown();
    m_ui.shutdown();
}

void EditorApplication::onFixedUpdate(float stepSeconds)
{
    m_context.play.fixedUpdate(stepSeconds, m_geometry, m_context.geometry, m_context.terrains, m_context.resources);
}

void EditorApplication::onUpdate(float deltaSeconds)
{
    // A click in the Game View takes the keys and the mouse for the game, which is only offered while a player or a
    // script is running.
    PlayMode& play = m_context.play;
    const bool running = play.isPlaying() && !play.isPaused();
    m_gameView->setCaptureAllowed(running && play.wantsInput(), running && play.wantsRelativeMouse());
    const bool captured = m_gameView->captured();
    const bool relativeMouse = captured && play.wantsRelativeMouse();
    if (relativeMouse != m_mouseCaptured)
    {
        m_mouseCaptured = relativeMouse;
        window().setMouseCaptured(relativeMouse);
    }
    std::optional<ScriptPointer> pointer;
    if (running && !relativeMouse && m_gameView->mouse())
    {
        const UiMouse& mouse = *m_gameView->mouse();
        pointer = scriptPointerAt(m_context.gameRenderSettings(), m_gameView->frameWidth(), m_gameView->frameHeight(),
                                  mouse.position, mouse.down);
    }
    const auto ready = play.update(deltaSeconds, captured ? playerInputFrom(input().state()) : PlayerInput{},
                                   captured ? &input().state() : nullptr, pointer);
    if (ready)
        resumeAfterSceneLoad(*ready);
    play.interpolate(fixedStepAlpha());
    updateInterface(captured);
    m_preferences.saveIfChanged(m_context.gizmo, m_context.place, m_context.guidance, m_context.renderPreset);
#if !defined(RM_ENABLE_ASSERTS)
    m_secondsSinceAssetCheck += deltaSeconds;
    if (m_secondsSinceAssetCheck >= kAssetCheckSeconds)
    {
        m_secondsSinceAssetCheck = 0.0f;
        m_context.refreshAssetsNow = true;
    }
#endif
    if (m_project && m_context.refreshAssetsNow) { refreshImports(); }
}

#if defined(RM_ENABLE_ASSERTS)
Application::LiveWorld EditorApplication::liveWorld(bool guest)
{
    if (!guest)
    {
        return {&m_context.activeScene(), &m_context.components, &m_context.assets,
                m_project ? m_project->descriptor.name : "Editor", &m_context.resources, m_context.gameRenderSettings()};
    }
    auto* world = m_context.play.guest().active();
    if (!world || !world->scripts()) { return {}; }
    return {world->liveScene(), &world->liveTypes(), &world->liveAssets(), std::string(world->sceneName()),
            &world->liveResources(), world->renderSettings()};
}

Application::ReloadResult EditorApplication::onReloadProject()
{
    ReloadResult result{refreshImports(), 0};
    auto* guest = m_context.play.guest().active();
    if (guest) { result.applied += guest->reloadResources(result.failed); }
    for (auto* scripts : {m_context.play.scripts(), guest ? guest->scripts() : nullptr})
    {
        if (scripts)
        {
            result.applied += scripts->reloadChanged(result.failed);
            result.applied += scripts->screens().reloadChanged(result.failed);
        }
    }
    return result;
}
#endif

uint32_t EditorApplication::refreshImports()
{
    m_context.refreshAssetsNow = false;
    const std::vector<Guid> changedAssets =
        m_context.assets.update(m_context.importers, renderer(), m_context.resources);
    for (const Guid& changed : changedAssets)
    {
        m_context.thumbnails.invalidate(changed);
    }
    if (!changedAssets.empty())
    {
        loadGeometryAssets(m_context.assets, m_context.geometry, changedAssets);
        loadTerrainAssets(m_context.assets, m_context.terrains, changedAssets);
    }
    std::vector<std::function<void()>> afterRefresh = std::move(m_context.afterAssetRefresh);
    m_context.afterAssetRefresh.clear();
    for (const std::function<void()>& action : afterRefresh)
    {
        action();
    }
    return static_cast<uint32_t>(changedAssets.size());
}

void EditorApplication::onRender(FrameView& frame)
{
    // Shapes get their meshes before anything is drawn from the scene.
    m_geometry.update(m_context.activeScene(), renderer(), m_context.resources, m_context.geometry, m_context.terrains);
    m_context.play.renderGuest(renderer(), fixedStepAlpha());
    // Rendered first: the scene renderer's draw lists are reused for the Scene View's frame below.
    renderGameView(frame.clearColor);
    m_context.thumbnails.renderNext(renderer(), m_context.assets, m_context.resources);
    m_context.paletteThumbnails.renderNext(renderer(), m_context.resources, m_geometry);

    // The view's size from the latest UI frame; 0 x 0 (nothing rendered) while it is closed or hidden.
    frame.width = m_viewport->frameWidth();
    frame.height = m_viewport->frameHeight();
    frame.output = FrameOutput::Texture;
    frame.target = view_targets::kScene;
    if (frame.width == 0 || frame.height == 0)
    {
        return;
    }
    frame.settings = m_context.renderSettings;
    auto* screens = m_context.play.screens();
    if (screens)
    {
        screens = screens->prepare(renderer());
    }
    const bool hasCamera = m_sceneRenderer.buildFrame(m_context.activeScene(), m_context.resources, frame, screens);
    frame.grid = GridSettings{};
    m_context.prepareSceneView(frame, hasCamera);
}

void EditorApplication::renderGameView(const glm::vec4& clearColor)
{
    FrameView frame{.width = m_gameView->frameWidth(),
                    .height = m_gameView->frameHeight(),
                    .clearColor = clearColor,
                    .settings = m_context.gameRenderSettings(),
                    .output = FrameOutput::Texture,
                    .target = view_targets::kGame};
    if (frame.width == 0 || frame.height == 0)
    {
        return;
    }
    if (const std::optional<ImageRect> image = viewportImageRect(frame.settings, frame.width, frame.height))
    {
        m_context.gameAspectRatio = image->aspectRatio;
    }
    // The game's own camera, as in the runtime; no grid.
    auto* screens = m_context.play.screens();
    if (screens)
    {
        screens = screens->prepare(renderer());
    }
    const bool hasCamera = m_sceneRenderer.buildFrame(m_context.activeScene(), m_context.resources, frame, screens);
    // A game with only an interface (a menu, say) has no camera, but still has something to show.
    frame.ui = m_interfaceFrame.quads;
    m_gameView->setHasCamera(hasCamera || !frame.ui.empty());
    if (hasCamera || !frame.ui.empty())
    {
        renderer().render(frame);
        const auto& stats = renderer().stats(frame.target);
        if (stats.internalHeight)
        {
            m_context.gameAspectRatio = static_cast<float>(stats.internalWidth) / static_cast<float>(stats.internalHeight);
        }
    }
}

void EditorApplication::onCloseRequested()
{
    afterSavingChanges([this] { requestQuit(); });
}

void EditorApplication::onRenderOverlay()
{
    if (m_workspaces.beforeFrame() != nullptr)
    {
        m_panels.showOnly(m_workspaces.panelsToOpen());
    }
    m_ui.beginFrame();
    ImGuizmo::BeginFrame();
    if (m_chosenProject)
    {
        const std::filesystem::path file = *m_chosenProject;
        m_chosenProject.reset();
        afterSavingChanges([this, file] { openProject(file); });
    }
    if (!m_context.graphToOpen.empty())
    {
        m_graph->open(m_context.graphToOpen);
        m_graph->setOpen(true);
        bringToFront(*m_graph);
        m_context.graphToOpen.clear();
    }
    handleShortcuts();
    drawMainMenu();
    drawUnsavedChangesPopup();
    if (m_project)
    {
        m_dockspace.draw(m_workspaces.current());
        m_panels.draw();
    }
    else if (const std::optional<WelcomeRequest> request = m_welcome->draw())
    {
        handleWelcomeRequest(*request);
    }
    m_ui.endFrame();
    m_workspaces.afterFrame();
    m_workspaces.rememberPanels(m_panels.openIds());
    updateWindowTitle();
}

void EditorApplication::handleWelcomeRequest(const WelcomeRequest& request)
{
    switch (request.kind)
    {
    case WelcomeRequest::Kind::Open:
        openProject(request.path);
        return;
    case WelcomeRequest::Kind::ChooseToOpen:
        chooseProjectToOpen();
        return;
    case WelcomeRequest::Kind::Create:
    {
        // New projects start empty, so the Scene View offers its starter card.
        const Scene starter;
        const Result<std::filesystem::path> created =
            createProject(request.path, request.name, starter, m_context.components);
        if (!created)
        {
            reportProjectError("Could not create the project", created.error().message);
            return;
        }
        RM_LOG_INFO("Editor", "Created project {} in {}", request.name, pathToUtf8(created->parent_path()));
        openProject(*created);
        return;
    }
    }
}

void EditorApplication::chooseProjectToOpen()
{
    platform().showOpenFileDialog("RetroModern project", kProjectFileExtension,
                                  [this](const std::filesystem::path& file) { m_chosenProject = file; });
}

bool EditorApplication::openProject(const std::filesystem::path& file)
{
    const Result<ProjectDescriptor> descriptor = loadProject(file);
    if (!descriptor)
    {
        reportProjectError("Could not open the project", descriptor.error().message);
        return false;
    }
    std::error_code error;
    EditorProject project{.file = std::filesystem::absolute(file, error), .descriptor = *descriptor};
    if (error)
    {
        project.file = file;
    }

    m_context.play.stop();
    const std::filesystem::path scenePath = project.startupScenePath();
    if (std::filesystem::exists(scenePath, error))
    {
        if (const Result<void> loaded = loadScene(scenePath, m_context.components, m_context.scene); !loaded)
        {
            reportProjectError("Could not open the project's startup scene", loaded.error().message);
            return false;
        }
    }
    else
    {
        RM_LOG_WARN("Editor", "The startup scene {} does not exist; the project opens with an empty scene",
                    pathToUtf8(scenePath));
        m_context.scene.clear();
    }
    m_context.history.clear();
    m_context.selection.clear();
    m_context.assets.unload(m_context.resources);
    m_context.thumbnails.clear();
    m_context.assets.refresh(project.root(), m_context.importers);
    m_context.assets.importAll(m_context.importers, renderer(), m_context.resources);
    m_context.geometry.clear();
    m_context.terrains.clear();
    loadGeometryAssets(m_context.assets, m_context.geometry);
    loadTerrainAssets(m_context.assets, m_context.terrains);
    m_project = std::move(project);
    m_context.projectRoot = m_project->root();
#if defined(RM_ENABLE_ASSERTS)
    watchProject(m_context.projectRoot);
#endif
    m_context.inspectEditCulling = false;
    m_context.inspectPlayCulling = true;
    m_context.inspectedCamera.reset();
    m_context.projectRenderPreset = m_project->descriptor.defaultRenderPreset;
    m_recent.add(m_project->file);
    m_recent.save();
    RM_LOG_INFO("Editor", "Opened project {} ({})", m_project->descriptor.name, pathToUtf8(m_project->file));
    return true;
}

bool EditorApplication::saveCurrentScene()
{
    if (!m_project)
    {
        return false;
    }
    const std::filesystem::path path = m_project->startupScenePath();
    // The meshes first: a scene that names a mesh file that was never written would lose the object's edits.
    if (const Result<std::size_t> meshes =
            saveChangedGeometry(m_project->root(), m_context.assets, m_context.geometry, m_context.scene);
        !meshes)
    {
        reportProjectError("Could not save the editable shapes", meshes.error().message);
        return false;
    }
    if (const Result<std::size_t> terrains =
            saveChangedTerrains(m_project->root(), m_context.assets, m_context.terrains, m_context.scene);
        !terrains)
    {
        reportProjectError("Could not save the terrains", terrains.error().message);
        return false;
    }
    if (const Result<void> saved = saveScene(path, m_context.scene, m_context.components); !saved)
    {
        reportProjectError("Could not save the scene", saved.error().message);
        return false;
    }
    m_context.history.markSaved();
    RM_LOG_INFO("Editor", "Saved {}", pathToUtf8(path));
    return true;
}

void EditorApplication::closeProject()
{
    m_context.play.stop();
    m_context.scene.clear();
    m_context.history.clear();
    m_context.selection.clear();
    m_context.assets.unload(m_context.resources);
    m_context.geometry.clear();
    m_context.terrains.clear();
    m_context.thumbnails.clear();
    m_context.projectRoot.clear();
    m_context.inspectEditCulling = false;
    m_context.inspectPlayCulling = true;
    m_context.inspectedCamera.reset();
    m_context.projectRenderPreset.clear();
    m_context.afterAssetRefresh.clear();
#if defined(RM_ENABLE_ASSERTS)
    watchProject({});
#endif
    m_project.reset();
}

void EditorApplication::reportProjectError(std::string_view what, std::string_view why)
{
    RM_LOG_ERROR("Editor", "{}: {}", what, why);
    m_welcome->showError(std::format("{}: {}", what, why));
}

void EditorApplication::afterSavingChanges(std::function<void()> action)
{
    if (m_project && m_context.history.isModified())
    {
        m_afterSaving = std::move(action);
        return;
    }
    action();
}

void EditorApplication::drawUnsavedChangesPopup()
{
    constexpr const char* kPopup = "Unsaved Changes";
    if (m_afterSaving && !ImGui::IsPopupOpen(kPopup))
    {
        ImGui::OpenPopup(kPopup);
    }
    if (!ImGui::BeginPopupModal(kPopup, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }
    ImGui::Text("The scene of %s has changes that are not saved.", m_project ? m_project->descriptor.name.c_str() : "");
    ImGui::TextColored(defaultTheme().colors.textMuted, "Changes that are not saved are lost.");
    ImGui::Spacing();
    std::function<void()> action;
    if (ImGui::Button("Save"))
    {
        if (saveCurrentScene())
        {
            action = std::move(m_afterSaving);
        }
        m_afterSaving = nullptr;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Don't Save"))
    {
        action = std::move(m_afterSaving);
        m_afterSaving = nullptr;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        m_afterSaving = nullptr;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    if (action)
    {
        action();
    }
}

void EditorApplication::updateWindowTitle()
{
    std::string title = "RetroModern Editor";
    if (m_project)
    {
        title += " - " + m_project->descriptor.name;
        if (m_context.history.isModified())
        {
            title += " *";
        }
    }
    if (title != m_windowTitle)
    {
        window().setTitle(title);
        m_windowTitle = std::move(title);
    }
}

void EditorApplication::drawMainMenu()
{
    if (!ImGui::BeginMainMenuBar())
    {
        return;
    }
    if (ImGui::BeginMenu("File"))
    {
        drawFileMenuItems();
        ImGui::EndMenu();
    }
    if (!m_project)
    {
        ImGui::EndMainMenuBar();
        return;
    }
    if (ImGui::BeginMenu("Edit"))
    {
        drawEditMenuItems();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Create"))
    {
        drawCreateMenuItems();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View"))
    {
        m_panels.drawMenuItems();
        ImGui::Separator();
        if (ImGui::BeginMenu("Workspace"))
        {
            const std::span<const Workspace> all = workspaces();
            for (std::size_t index = 0; index < all.size(); ++index)
            {
                if (ImGui::MenuItem(all[index].name, nullptr, index == m_workspaces.currentIndex()))
                {
                    m_workspaces.select(index);
                }
                ImGui::SetItemTooltip("%s", all[index].tooltip);
            }
            ImGui::EndMenu();
        }
        ImGui::SetItemTooltip("Switch to another set of panels with its own layout. Each workspace remembers its "
                              "layout.");
        if (ImGui::MenuItem("Reset Layout"))
        {
            m_dockspace.resetLayout();
            m_panels.showOnly(m_workspaces.current().panels);
        }
        ImGui::SetItemTooltip("Put this workspace's panels back where they were when it was first opened.");
        ImGui::EndMenu();
    }
    drawPlayControls();
    ImGui::EndMainMenuBar();
}

void EditorApplication::drawFileMenuItems()
{
    if (ImGui::MenuItem("New Project..."))
    {
        afterSavingChanges([this] { closeProject(); });
    }
    ImGui::SetItemTooltip("Go to the welcome screen to create a project.");
    if (ImGui::MenuItem("Open Project...", "Ctrl+O"))
    {
        chooseProjectToOpen();
    }
    ImGui::SetItemTooltip("Choose a .rmproject file to open.");
    if (ImGui::MenuItem("Close Project", nullptr, false, m_project.has_value()))
    {
        afterSavingChanges([this] { closeProject(); });
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Save Scene", "Ctrl+S", false, m_project.has_value()))
    {
        saveCurrentScene();
    }
    ImGui::SetItemTooltip("Save the scene to the project's startup scene file. Play mode does not change it.");
    ImGui::Separator();
    if (ImGui::MenuItem("Exit", "Alt+F4"))
    {
        afterSavingChanges([this] { requestQuit(); });
    }
}

void EditorApplication::drawPlayControls()
{
    PlayMode& play = m_context.play;
    // Centred in the menu bar, away from the menus.
    const ImGuiStyle& style = ImGui::GetStyle();
    const float width = ImGui::CalcTextSize("Stop").x + ImGui::CalcTextSize("Resume").x +
                        ImGui::CalcTextSize("Reload Scripts").x + ImGui::CalcTextSize("Save & Run in Runtime").x +
                        style.FramePadding.x * 8.0f + style.ItemSpacing.x * 3.0f;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), (ImGui::GetWindowWidth() - width) * 0.5f));
    const EditorTheme& theme = defaultTheme();
    // The button toggles play, so the colours are pushed and popped by the state it was drawn in.
    const bool playing = play.isPlaying();
    if (playing)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, theme.colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme.colors.accentHover);
    }
    if (ImGui::Button(playing ? "Stop" : "Play"))
    {
        togglePlay();
    }
    if (playing)
    {
        ImGui::PopStyleColor(2);
    }
    ImGui::SetItemTooltip("%s", playing ? "Stop playing and return to the scene as it was before Play (Ctrl+P)."
                                        : "Play the scene in the Game View. Play runs on a copy: everything that "
                                          "happens while playing is discarded when you stop (Ctrl+P).");
    ImGui::BeginDisabled(!m_project || play.isPlaying());
    const bool modified = m_context.history.isModified();
    if (ImGui::Button(modified ? "Save & Run in Runtime" : "Run in Runtime"))
    {
        m_context.history.endEdit();
        const auto directory = platform().executableDirectory();
        auto runtime = directory / "RetroModernRuntime.exe";
        std::error_code error;
        if (!std::filesystem::is_regular_file(runtime, error))
        {
            runtime = (directory / ".." / "Runtime" / "RetroModernRuntime.exe").lexically_normal();
        }
        if (!std::filesystem::is_regular_file(runtime, error))
        {
            RM_LOG_ERROR("Editor", "Build RetroModernRuntime or install it beside the editor. Missing {}",
                         pathToUtf8(runtime));
        }
        else if (m_graph->saveIfDirty() && (!modified || saveCurrentScene()))
        {
            if (auto result = platform().launchWithFile(runtime, "--project", m_project->file); !result)
            {
                RM_LOG_ERROR("Editor", "{}", result.error().message);
            }
            else
            {
                RM_LOG_INFO("Editor", "Launched {} in Runtime", pathToUtf8(m_project->file));
            }
        }
    }
    ImGui::SetItemTooltip("Save changes and launch the project's startup scene in a separate window. "
                          "Close that window to end the run. Editor preview settings stay here.");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(!play.isPlaying());
    if (ImGui::Button(play.isPaused() ? "Resume" : "Pause"))
    {
        play.setPaused(!play.isPaused());
    }
    ImGui::SetItemTooltip("Freeze or continue the game while playing (Ctrl+Shift+P).");
    if (ImGui::Button("Reload Scripts"))
    {
        m_graph->saveIfDirty();
        play.reloadScripts();
    }
    ImGui::SetItemTooltip("Run the scripts again from their files, so changes you saved take effect without stopping. "
                          "What the scripts did to the scene stays; what they remembered is lost.");
    ImGui::EndDisabled();
}

void EditorApplication::togglePlay()
{
    PlayMode& play = m_context.play;
    if (!m_project)
    {
        return;
    }
    if (play.isPlaying())
    {
        play.stop();
        bringToFront(*m_viewport);
        return;
    }
    m_context.history.endEdit();
    m_graph->saveIfDirty();
    if (Result<void> started =
            play.start(m_context.scene, m_context.components, m_showcase, m_context.resources, m_context.projectRoot);
        !started)
    {
        RM_LOG_ERROR("Editor", "Could not start playing: {}", started.error().message);
        return;
    }
    bringToFront(*m_gameView);
}

void EditorApplication::bringToFront(const IEditorPanel& panel)
{
    // Selects the panel's tab when it shares a dock area with another view.
    if (panel.isOpen())
    {
        ImGui::SetWindowFocus(panel.displayName());
    }
}

void EditorApplication::drawEditMenuItems()
{
    // The menu edits the scene being worked on, which is not shown while playing.
    const bool editing = !m_context.play.isPlaying();
    CommandHistory& history = m_context.history;
    const std::string undo = history.canUndo() ? "Undo " + history.undoName() : std::string("Undo");
    if (ImGui::MenuItem(undo.c_str(), "Ctrl+Z", false, editing && history.canUndo()))
    {
        history.undo();
    }
    const std::string redo = history.canRedo() ? "Redo " + history.redoName() : std::string("Redo");
    if (ImGui::MenuItem(redo.c_str(), "Ctrl+Y", false, editing && history.canRedo()))
    {
        history.redo();
    }
    ImGui::Separator();
    const bool selected = !selectedRoots(m_context.scene, m_context.selection).empty();
    if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, editing && selected))
    {
        duplicateSelection();
    }
    ImGui::SetItemTooltip("Copy the selected objects with everything below them, and select the copies.");
    if (ImGui::MenuItem("Delete", "Del", false, editing && selected))
    {
        deleteSelection();
    }
    ImGui::SetItemTooltip("Remove the selected objects and everything below them.");
    ImGui::Separator();
    if (ImGui::MenuItem("Select All", "Ctrl+A", false, editing))
    {
        selectAll();
    }
    ImGui::SetItemTooltip("Select every object in the scene. Ctrl+click adds or removes one object, Shift+click in "
                          "the hierarchy selects a range.");
}

void EditorApplication::updateInterface(bool captured)
{
    PlayMode& play = m_context.play;
    UiFrameInput input{.width = m_gameView->frameWidth(), .height = m_gameView->frameHeight(), .renderer = &renderer()};
    if (play.isPlaying() && !play.isPaused())
    {
        input.mouse = m_gameView->mouse();
        // E only works while the player has the keys, so the prompt is only offered then.
        input.prompt = captured ? std::string_view(play.interactionPrompt()) : std::string_view();
    }
    m_interfaceFrame = m_interface.build(m_context.activeScene(), m_context.resources, input);
    for (const Guid& button : m_interfaceFrame.clicks)
    {
        play.click(button);
    }
    m_gameView->setOverButton(m_interfaceFrame.overButton);

    std::vector<glm::vec4> outlines;
    if (!play.isPlaying())
    {
        for (const Guid& selected : m_context.selection.objects())
        {
            const auto found = std::ranges::find(m_interfaceFrame.rects, selected, &UiElementRect::object);
            if (found != m_interfaceFrame.rects.end())
            {
                outlines.push_back(found->rect);
            }
        }
    }
    m_gameView->setOutlines(std::move(outlines));
}

void EditorApplication::createInterfaceObject(UiKind kind)
{
    Scene scratch;
    GameObject object = createUiObject(scratch, kind);
    Guid parent;
    Guid added = object.guid();
    if (kind != UiKind::Canvas)
    {
        for (const Guid& root : selectedRoots(m_context.scene, m_context.selection))
        {
            const GameObject selected = m_context.scene.findByGuid(root);
            if (selected.hasComponent<UiCanvasComponent>() || selected.hasComponent<UiRectComponent>())
            {
                parent = root;
                break;
            }
        }
        if (!parent.isValid())
        {
            // Without an interface object to put it in, it gets a canvas of its own.
            GameObject canvas = createUiObject(scratch, UiKind::Canvas);
            object.setParent(canvas, false);
            added = canvas.guid();
        }
    }
    addObjectFromScratch(m_context, scratch, added, std::ranges::find(uiKinds(), kind, &UiKindInfo::kind)->label,
                         parent);
}

void EditorApplication::drawCreateMenuItems()
{
    for (const ObjectKindInfo& info : objectKinds())
    {
        if (info.startsGroup)
        {
            ImGui::Separator();
        }
        if (ImGui::MenuItem(info.label, nullptr, false, !m_context.play.isPlaying()))
        {
            // New objects appear at the point the viewport camera orbits around.
            Scene scratch;
            const Guid id = createObject(scratch, info.kind, m_context.camera.pivot()).guid();
            addObjectFromScratch(m_context, scratch, id, info.label);
        }
        ImGui::SetItemTooltip("%s", info.tooltip);
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Player", nullptr, false, !m_context.play.isPlaying()))
    {
        Scene scratch;
        const Guid id = createPlayerObject(scratch, m_context.camera.pivot()).guid();
        addObjectFromScratch(m_context, scratch, id, "Player");
    }
    ImGui::SetItemTooltip(
        "A character you walk, run and jump with the keyboard and mouse while playing, with a camera at its "
        "eyes. Switch it to third person in the Inspector.");

    if (ImGui::BeginMenu("UI", !m_context.play.isPlaying()))
    {
        for (const UiKindInfo& info : uiKinds())
        {
            if (ImGui::MenuItem(info.label))
            {
                createInterfaceObject(info.kind);
            }
            ImGui::SetItemTooltip("%s", info.tooltip);
        }
        ImGui::EndMenu();
    }
    ImGui::SetItemTooltip("Text, pictures, boxes and buttons drawn over the game. They go below the selected interface "
                          "object, or below a new canvas.");

    if (ImGui::BeginMenu("Shapes", !m_context.play.isPlaying()))
    {
        for (const geometry::ShapeInfo& info : geometry::shapeKinds())
        {
            if (ImGui::MenuItem(info.label))
            {
                Scene scratch;
                const Guid id = createShapeObject(scratch, info.kind, m_context.camera.pivot()).guid();
                addObjectFromScratch(m_context, scratch, id, info.label);
            }
            ImGui::SetItemTooltip("%s", info.tooltip);
        }
        ImGui::EndMenu();
    }
    ImGui::SetItemTooltip("Solid building blocks you can resize, such as boxes and ramps.");

    if (ImGui::BeginMenu("Path", !m_context.play.isPlaying()))
    {
        for (const geometry::PathProfileInfo& info : geometry::pathProfiles())
        {
            if (ImGui::MenuItem(info.label))
            {
                Scene scratch;
                const Guid id = createPathObject(scratch, info.profile, m_context.camera.pivot()).guid();
                addObjectFromScratch(m_context, scratch, id, info.label);
                m_context.tools.setActive(kPathToolId, m_context);
            }
            ImGui::SetItemTooltip("%s Click in the Scene View to add its points.", info.tooltip);
        }
        ImGui::EndMenu();
    }
    ImGui::SetItemTooltip("Roads, walls, fences and boundaries that run through points you click.");

    if (ImGui::BeginMenu("Terrain", !m_context.play.isPlaying()))
    {
        struct TerrainSize
        {
            const char* label;
            uint32_t cells;
            const char* tooltip;
        };
        constexpr std::array<TerrainSize, 4> kSizes{{
            {"Small (64 m)", 64, "A flat 64 m square of ground, with a point every metre."},
            {"Medium (128 m)", 128, "A flat 128 m square of ground, with a point every metre."},
            {"Large (256 m)", 256, "A flat 256 m square of ground, with a point every metre."},
            {"Huge (512 m)", 512, "A flat 512 m square of ground, with a point every metre. Slower to edit."},
        }};
        for (const TerrainSize& size : kSizes)
        {
            if (ImGui::MenuItem(size.label))
            {
                Scene scratch;
                const Guid id =
                    createTerrainObject(scratch, m_context.terrains, size.cells, 1.0f, m_context.camera.pivot()).guid();
                addObjectFromScratch(m_context, scratch, id, "Terrain");
                m_context.tools.setActive(kTerrainToolId, m_context);
            }
            ImGui::SetItemTooltip("%s", size.tooltip);
        }
        ImGui::EndMenu();
    }
    ImGui::SetItemTooltip("Ground you can raise, lower, smooth and paint. Pick the Terrain tool to sculpt it.");
}

void EditorApplication::handleShortcuts()
{
    // Text fields handle these keys themselves while they are being edited.
    if (ImGui::GetIO().WantTextInput)
    {
        return;
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal))
    {
        chooseProjectToOpen();
    }
    if (!m_project)
    {
        return;
    }
    // The Visual Script panel uses Ctrl+S, Ctrl+Z, Ctrl+Y and Delete for its graph while it has the keyboard.
    const bool graphHasKeys = m_graph->isOpen() && m_graph->hasFocus();
    if (!graphHasKeys && ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
    {
        saveCurrentScene();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_P, ImGuiInputFlags_RouteGlobal))
    {
        togglePlay();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_P, ImGuiInputFlags_RouteGlobal))
    {
        m_context.play.setPaused(!m_context.play.isPaused());
    }
    if (m_context.play.isPlaying() || graphHasKeys)
    {
        return;
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    {
        m_context.history.undo();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal) ||
        ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    {
        m_context.history.redo();
    }
    if (ImGui::Shortcut(ImGuiKey_Delete, ImGuiInputFlags_RouteGlobal))
    {
        deleteSelection();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D, ImGuiInputFlags_RouteGlobal))
    {
        duplicateSelection();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_A, ImGuiInputFlags_RouteGlobal))
    {
        selectAll();
    }
}

void EditorApplication::deleteSelection()
{
    std::vector<Guid> roots = selectedRoots(m_context.scene, m_context.selection);
    if (roots.empty())
    {
        return;
    }
    m_context.history.execute(
        std::make_unique<DeleteObjectsCommand>(m_context.scene, m_context.components, std::move(roots)));
    m_context.selection.clear();
}

void EditorApplication::duplicateSelection()
{
    const std::vector<Guid> roots = selectedRoots(m_context.scene, m_context.selection);
    if (roots.empty())
    {
        return;
    }
    const std::string name = roots.size() == 1 ? "Duplicate " + m_context.scene.findByGuid(roots[0]).name()
                                               : std::format("Duplicate {} Objects", roots.size());
    // With Snap to objects on, the copy stands beside the original instead of inside it.
    const glm::mat4 delta =
        m_context.gizmo.objectSnap ? glm::translate(glm::mat4(1.0f), besideOffset(m_context, roots)) : glm::mat4(1.0f);
    std::vector<std::unique_ptr<ICommand>> commands;
    std::vector<Guid> copies;
    appendCopyCommands(m_context, roots, delta, name, commands, copies);
    if (commands.size() == 1)
    {
        m_context.history.execute(std::move(commands.front()));
    }
    else
    {
        m_context.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
    }
    m_context.history.endEdit();
    m_context.selection.set(copies);
}

void EditorApplication::selectAll()
{
    std::vector<Guid> all;
    const auto collect = [&all](const auto& self, const GameObject& object) -> void
    {
        all.push_back(object.guid());
        for (const GameObject& child : object.children())
        {
            self(self, child);
        }
    };
    for (const Guid& root : m_context.scene.rootObjects())
    {
        collect(collect, m_context.scene.findByGuid(root));
    }
    m_context.selection.set(all);
}

} // namespace rm::editor
