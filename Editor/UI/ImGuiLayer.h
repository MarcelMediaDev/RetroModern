// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/ImGuiLayer.h
//  Description: Owns the Dear ImGui context and its SDL3 and OpenGL3 backends: feeds it the window's events, starts
//               each UI frame and draws it on top of the rendered frame.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

namespace rm
{
class Window;
}

namespace rm::editor
{

class ImGuiLayer
{
public:
    ImGuiLayer() = default;
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;
    ImGuiLayer(ImGuiLayer&&) = delete;
    ImGuiLayer& operator=(ImGuiLayer&&) = delete;

    // Requires the window's GL context to be current. ImGui's own saving of the layout is off; the WorkspaceManager
    // saves and loads layouts.
    [[nodiscard]] Result<void> initialize(Window& window);
    void shutdown();

    // An SDL_Event, as passed to Platform's event hook.
    void processEvent(const void* nativeEvent);

    // Between beginFrame() and endFrame() the editor builds its UI with ImGui calls; endFrame() draws it into the
    // window's back buffer.
    void beginFrame();
    void endFrame();

private:
    bool m_initialized = false;
};

} // namespace rm::editor
