// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

#include "Editor/Commands/SceneCommands.h"
#include "Editor/Panels/AssetBrowserPanel.h"
#include "Editor/Panels/ConsolePanel.h"
#include "Editor/Panels/DiagnosticsPanel.h"
#include "Editor/Panels/GameViewPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Editor/Scene/Duplicate.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/UI/Theme.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Serialization/ProjectSerializer.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <imgui.h>

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

#include <algorithm>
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
constexpr float kAssetCheckSeconds = 0.5f;

ApplicationDesc editorDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernEditor";
    desc.window.title = "RetroModern Editor";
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
    const std::filesystem::path userData = platform().userDataDirectory("Editor");
    m_workspaces.initialize(userData);
    m_recent.load(userData.empty() ? std::filesystem::path() : userData / kRecentProjectsFile);
    m_welcome.emplace(platform(), m_recent);
    if (const std::filesystem::path documents = platform().documentsDirectory(); !documents.empty())
    {
        m_welcome->setDefaultLocation(documents / "RetroModern");
    }

    m_panels.emplace<HierarchyPanel>(m_context);
    m_viewport = &m_panels.emplace<ViewportPanel>(renderer(), m_context);
    m_gameView = &m_panels.emplace<GameViewPanel>(renderer());
    m_panels.emplace<InspectorPanel>(m_context);
    m_panels.emplace<ConsolePanel>(m_log);
    m_panels.emplace<DiagnosticsPanel>(renderer(), m_context);
    m_panels.emplace<AssetBrowserPanel>(renderer(), m_context);
    m_panels.showOnly(m_workspaces.current().panels);
    return {};
}

void EditorApplication::onShutdown()
{
    m_workspaces.save();
    platform().setEventHook({});
    m_ui.shutdown();
}

void EditorApplication::onUpdate(float deltaSeconds)
{
    m_context.play.update(deltaSeconds);
    m_secondsSinceAssetCheck += deltaSeconds;
    if (m_project && m_secondsSinceAssetCheck >= kAssetCheckSeconds)
    {
        m_secondsSinceAssetCheck = 0.0f;
        for (const Guid& changed : m_context.assets.update(m_context.importers, renderer(), m_context.resources))
        {
            m_context.thumbnails.invalidate(changed);
        }
    }
}

void EditorApplication::onRender(FrameView& frame)
{
    // Rendered first: the scene renderer's draw lists are reused for the Scene View's frame below.
    renderGameView(frame.clearColor);
    m_context.thumbnails.renderNext(renderer(), m_context.assets, m_context.resources);

    frame.settings = m_context.renderSettings;
    m_sceneRenderer.buildFrame(m_context.activeScene(), m_context.resources, frame);
    frame.grid = GridSettings{};
    frame.camera = m_context.camera.camera();
    // The view's size from the latest UI frame; 0 x 0 (nothing rendered) while it is closed or hidden.
    frame.width = m_viewport->frameWidth();
    frame.height = m_viewport->frameHeight();
    frame.output = FrameOutput::Texture;
    frame.target = view_targets::kScene;
}

void EditorApplication::renderGameView(const glm::vec4& clearColor)
{
    FrameView frame{.width = m_gameView->frameWidth(),
                    .height = m_gameView->frameHeight(),
                    .clearColor = clearColor,
                    .settings = m_context.renderSettings,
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
    const bool hasCamera = m_sceneRenderer.buildFrame(m_context.activeScene(), m_context.resources, frame);
    m_gameView->setHasCamera(hasCamera);
    if (hasCamera)
    {
        renderer().render(frame);
    }
}

void EditorApplication::onCloseRequested()
{
    afterSavingChanges([this] { requestQuit(); });
}

void EditorApplication::onRenderOverlay()
{
    if (const Workspace* switched = m_workspaces.beforeFrame())
    {
        m_panels.showOnly(switched->panels);
    }
    m_ui.beginFrame();
    ImGuizmo::BeginFrame();
    if (m_chosenProject)
    {
        const std::filesystem::path file = *m_chosenProject;
        m_chosenProject.reset();
        afterSavingChanges([this, file] { openProject(file); });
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
        // New projects start with the sample objects, so there is something to look at and play.
        Scene starter;
        m_showcase.create(starter);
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
    m_project = std::move(project);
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
    m_context.thumbnails.clear();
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
    const float width = ImGui::CalcTextSize("Stop").x + ImGui::CalcTextSize("Resume").x + style.FramePadding.x * 4.0f +
                        style.ItemSpacing.x;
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
    ImGui::BeginDisabled(!play.isPlaying());
    if (ImGui::Button(play.isPaused() ? "Resume" : "Pause"))
    {
        play.setPaused(!play.isPaused());
    }
    ImGui::SetItemTooltip("Freeze or continue the game while playing (Ctrl+Shift+P).");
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
    if (Result<void> started = play.start(m_context.scene, m_context.components, m_showcase); !started)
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
            // Built in a scratch scene and copied in by the command, so undo and redo recreate the same object.
            Scene scratch;
            // New objects appear at the point the viewport camera orbits around.
            const Guid id = createObject(scratch, info.kind, m_context.camera.pivot()).guid();
            m_context.history.execute(std::make_unique<CreateObjectsCommand>(
                m_context.scene, m_context.components,
                serializeObjects(scratch, std::span(&id, 1), m_context.components),
                std::string("Create ") + info.label));
            m_context.selection.select(id);
        }
        ImGui::SetItemTooltip("%s", info.tooltip);
    }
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
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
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
    if (m_context.play.isPlaying())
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
    DuplicatedObjects copies = duplicateObjects(m_context.scene, roots, m_context.components);
    const std::string name = roots.size() == 1 ? "Duplicate " + m_context.scene.findByGuid(roots[0]).name()
                                               : std::format("Duplicate {} Objects", roots.size());
    m_context.history.execute(
        std::make_unique<CreateObjectsCommand>(m_context.scene, m_context.components, std::move(copies.text), name));
    m_context.selection.set(copies.roots);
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
