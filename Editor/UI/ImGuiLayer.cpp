// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/ImGuiLayer.cpp
//  Description: Dear ImGui context, backend setup and per-frame begin/end.
// =====================================================================================================================

#include "Editor/UI/ImGuiLayer.h"

#include "Editor/UI/Theme.h"
#include "Engine/Core/Log.h"
#include "Engine/Platform/Window.h"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

namespace rm::editor
{

ImGuiLayer::~ImGuiLayer()
{
    shutdown();
}

Result<void> ImGuiLayer::initialize(Window& window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    loadThemeFont(defaultTheme());
    applyTheme(defaultTheme(), window.displayScale());

    if (!ImGui_ImplSDL3_InitForOpenGL(static_cast<SDL_Window*>(window.nativeWindow()), window.nativeGLContext()))
    {
        ImGui::DestroyContext();
        return makeError(ErrorCode::Internal, "The ImGui SDL3 backend failed to start");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 450 core"))
    {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        return makeError(ErrorCode::Internal, "The ImGui OpenGL3 backend failed to start");
    }
    m_window = &window;
    m_initialized = true;
    RM_LOG_INFO("Editor", "Dear ImGui {} started, UI scale {:.2f}", ImGui::GetVersion(), uiScale());
    return {};
}

void ImGuiLayer::shutdown()
{
    if (!m_initialized)
    {
        return;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    m_initialized = false;
}

void ImGuiLayer::processEvent(const void* nativeEvent)
{
    if (m_initialized)
    {
        ImGui_ImplSDL3_ProcessEvent(static_cast<const SDL_Event*>(nativeEvent));
    }
}

void ImGuiLayer::beginFrame()
{
    if (const float scale = m_window->displayScale(); scale != uiScale())
    {
        applyTheme(defaultTheme(), scale);
        RM_LOG_INFO("Editor", "UI scale changed to {:.2f}", scale);
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace rm::editor
