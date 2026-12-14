// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/Application.h
//  Description: Application lifecycle shared by the editor and the standalone runtime. Starts the platform,
//               window, renderer and logging, runs the frame loop (events, fixed updates, update, render) and
//               shuts everything down in reverse order. Applications derive from it and override the hooks.
// =====================================================================================================================

#pragma once

#include "Engine/Core/FileLogSink.h"
#include "Engine/Core/FrameClock.h"
#include "Engine/Core/Result.h"
#include "Engine/Input/Input.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Renderer.h"

#include <glm/vec4.hpp>

#include <memory>
#include <string>
#include <vector>

namespace rm
{

struct ApplicationDesc
{
    // Used for the log file name (Logs/<name>.log beside the executable).
    std::string name = "RetroModern";
    WindowDesc window;
    double fixedStepSeconds = 1.0 / 60.0;
};

class Application
{
public:
    explicit Application(ApplicationDesc desc);
    virtual ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    // Runs until quit is requested. Returns the process exit code (0 on a clean exit).
    int run();

    void requestQuit() { m_quitRequested = true; }

protected:
    // Called once after all engine services exist. Returning an error aborts startup.
    virtual Result<void> onInit() { return {}; }
    // Called zero or more times per frame at the fixed rate (simulation, physics).
    virtual void onFixedUpdate(float /*stepSeconds*/) {}
    // Called once per frame with the variable frame delta.
    virtual void onUpdate(float /*deltaSeconds*/) {}
    // Called once per frame (not while minimised). Set the camera and draw list of `frame`; the application has
    // already filled in the window size and clear colour, and renders the frame after this returns.
    virtual void onRender(FrameView& /*frame*/) {}
    // Called after the frame was rendered and before it is shown, to draw on top of it (the editor's UI).
    virtual void onRenderOverlay() {}
    // Called when the user closes the window or the system asks the application to quit. The default quits; override
    // to ask first (for example about unsaved changes) and call requestQuit() later.
    virtual void onCloseRequested() { requestQuit(); }
    // Called once before engine services are destroyed.
    virtual void onShutdown() {}

    [[nodiscard]] Platform& platform() { return *m_platform; }
    [[nodiscard]] Window& window() { return *m_window; }
    [[nodiscard]] Renderer& renderer() { return *m_renderer; }
    [[nodiscard]] Input& input() { return m_input; }
    [[nodiscard]] const FrameClock& clock() const { return m_clock; }
    // How far this frame is between the last fixed step and the next, in [0, 1), to draw simulated objects in between.
    [[nodiscard]] float fixedStepAlpha() const { return m_fixedStep.interpolationAlpha(); }

    // Linear colour (convert display colours with glm::convertSRGBToLinear).
    void setClearColor(const glm::vec4& color) { m_clearColor = color; }

private:
    std::vector<uint32_t> m_surfacePixels;
    Result<void> startup();
    void runFrame();
    void shutdown();

    ApplicationDesc m_desc;
    std::unique_ptr<Platform> m_platform;
    std::unique_ptr<FileLogSink> m_logFile;
    std::unique_ptr<Window> m_window;
    std::unique_ptr<Renderer> m_renderer;
    Input m_input;
    FrameClock m_clock;
    FixedStepAccumulator m_fixedStep;
    glm::vec4 m_clearColor;
    float m_secondsSinceShaderCheck = 0.0f;
    bool m_quitRequested = false;
    bool m_initialized = false;
};

} // namespace rm
