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

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace rm
{

namespace detail
{
class HotReload;
class DeveloperBridge;
} // namespace detail

class Scene;
class ComponentRegistry;
class AssetDatabase;
class ResourceRegistry;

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
#if defined(RM_ENABLE_ASSERTS)
    struct ReloadResult
    {
        uint32_t applied = 0;
        uint32_t failed = 0;
    };
    void watchProject(const std::filesystem::path& root);
    virtual ReloadResult onReloadProject() { return {}; }
    void requestReload();
    struct LiveWorld
    {
        Scene* scene = nullptr;
        const ComponentRegistry* types = nullptr;
        const AssetDatabase* assets = nullptr;
        std::string name;
        const ResourceRegistry* resources = nullptr;
        RenderSettings settings;
    };
    virtual LiveWorld liveWorld(bool /*guest*/) { return {}; }
#endif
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
    // Wall times in milliseconds. Readback can include waiting for GPU work. Called only for a presented frame.
    virtual void onFramePresented(const FrameView&, float /*total*/, float /*readback*/, float /*present*/) {}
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
    void resumeAfterSceneLoad(FrameClock::Clock::time_point ready) { m_clock.resumeAt(ready); }
    // How far this frame is between the last fixed step and the next, in [0, 1), to draw simulated objects in between.
    [[nodiscard]] float fixedStepAlpha() const { return m_fixedStep.interpolationAlpha(); }

    // Linear colour (convert display colours with glm::convertSRGBToLinear).
    void setClearColor(const glm::vec4& color) { m_clearColor = color; }

private:
    std::vector<uint32_t> m_surfacePixels;
    std::vector<uint32_t> m_compactPixels;
    std::vector<uint32_t> m_surfaceColumns;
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
#if defined(RM_ENABLE_ASSERTS)
    std::unique_ptr<detail::HotReload> m_reload;
    std::unique_ptr<detail::HotReload> m_projectReload;
    uint64_t m_reloadBatch = 0;
    struct ReloadRecord
    {
        uint64_t id;
        ReloadResult result;
        float milliseconds;
        bool project;
    };
    std::array<ReloadRecord, 64> m_history{};
    void processReloads();
    friend class detail::DeveloperBridge;
    std::unique_ptr<detail::DeveloperBridge> m_bridge;
    PixelSize m_presentedSize{};
    bool m_paused = false;
    bool m_step = false;
    uint64_t m_updates = 0;
#endif
    bool m_quitRequested = false;
    bool m_initialized = false;
};

} // namespace rm
