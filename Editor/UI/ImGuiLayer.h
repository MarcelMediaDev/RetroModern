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

#include <filesystem>
#include <string>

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

    // Requires the window's GL context to be current. The dock layout and window positions are saved to
    // `layoutFile` (its folder is created) and restored from it on the next start.
    [[nodiscard]] Result<void> initialize(Window& window, const std::filesystem::path& layoutFile);
    void shutdown();

    // An SDL_Event, as passed to Platform's event hook.
    void processEvent(const void* nativeEvent);

    // Between beginFrame() and endFrame() the editor builds its UI with ImGui calls; endFrame() draws it into the
    // window's back buffer.
    void beginFrame();
    void endFrame();

private:
    std::string m_layoutFile; // ImGui keeps a pointer to the text
    bool m_initialized = false;
};

} // namespace rm::editor
