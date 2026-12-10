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

#include <system_error>

namespace rm::editor
{

ImGuiLayer::~ImGuiLayer()
{
    shutdown();
}

Result<void> ImGuiLayer::initialize(Window& window, const std::filesystem::path& layoutFile)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;

    std::error_code error;
    std::filesystem::create_directories(layoutFile.parent_path(), error);
    if (error)
    {
        RM_LOG_WARN("Editor", "The layout will not be saved: cannot create {}: {}", layoutFile.parent_path().string(),
                    error.message());
        io.IniFilename = nullptr;
    }
    else
    {
        m_layoutFile = layoutFile.string();
        io.IniFilename = m_layoutFile.c_str();
    }

    applyTheme(defaultTheme());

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
    m_initialized = true;
    RM_LOG_INFO("Editor", "Dear ImGui {} started", ImGui::GetVersion());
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
