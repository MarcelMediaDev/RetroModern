// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/Application.cpp
//  Description: Implementation of the shared application lifecycle and frame loop.
// =====================================================================================================================

#include "Engine/Application/Application.h"

#include "Engine/Application/HotReload.h"
#include "Engine/Application/SurfaceScale.h"
#include "Engine/Core/Log.h"
#include "Engine/Serialization/DeveloperBridge.h"

#include <glm/gtc/color_space.hpp>

#include <chrono>
#include <filesystem>
#include <system_error>
#include <thread>
#include <utility>

namespace rm
{

namespace
{

#if defined(RM_ENABLE_ASSERTS)
constexpr bool kDebugGraphics = true;
constexpr bool kShaderHotReload = true;
#else
constexpr bool kDebugGraphics = false;
constexpr bool kShaderHotReload = false;
#endif

// Debug/Dev builds read the shaders from the source tree so that saving a shader is enough to reload it; when the
// executable runs without its source tree, they use the copy beside the executable like Release builds.
std::filesystem::path shaderDirectory(const std::filesystem::path& executableDirectory)
{
#if defined(RM_SHADER_SOURCE_DIR)
    const std::filesystem::path sourceDirectory(RM_SHADER_SOURCE_DIR);
    if (std::error_code error; std::filesystem::is_directory(sourceDirectory, error))
    {
        return sourceDirectory;
    }
#endif
    return executableDirectory / "Shaders";
}

constexpr glm::vec4 kDefaultClearColorSrgb{0.08f, 0.08f, 0.1f, 1.0f};

} // namespace

Application::Application(ApplicationDesc desc)
    : m_desc(std::move(desc))
    , m_fixedStep(m_desc.fixedStepSeconds)
    , m_clearColor(glm::convertSRGBToLinear(kDefaultClearColorSrgb))
{
}

Application::~Application()
{
    shutdown();
}

int Application::run()
{
    if (const Result<void> started = startup(); !started)
    {
        RM_LOG_FATAL("Application", "Startup failed: {}", started.error().message);
        shutdown();
        return 1;
    }

    while (!m_quitRequested)
    {
        runFrame();
    }

    shutdown();
    return 0;
}

Result<void> Application::startup()
{
    Result<std::unique_ptr<Platform>> platform = Platform::initialize();
    if (!platform)
    {
        return std::unexpected(platform.error());
    }
    m_platform = std::move(*platform);

    const std::filesystem::path executableDirectory = m_platform->executableDirectory();
    Result<std::unique_ptr<FileLogSink>> logFile =
        FileLogSink::open(executableDirectory / "Logs" / (m_desc.name + ".log"));
    if (logFile)
    {
        m_logFile = std::move(*logFile);
    }
    else
    {
        RM_LOG_WARN("Application", "File logging disabled: {}", logFile.error().message);
    }
    RM_LOG_INFO("Application", "Starting {}", m_desc.name);

    WindowDesc windowDesc = m_desc.window;
    windowDesc.debugContext = windowDesc.debugContext || kDebugGraphics;
    Result<std::unique_ptr<Window>> window = Window::create(windowDesc);
    if (!window)
    {
        return std::unexpected(window.error());
    }
    m_window = std::move(*window);

    const std::filesystem::path shaders = shaderDirectory(executableDirectory);
    RM_LOG_INFO("Application", "Shaders from {}{}", shaders.string(),
                kShaderHotReload ? " (reloaded when they change)" : "");
    Result<std::unique_ptr<Renderer>> renderer = Renderer::create(RendererDesc{
        .loadProc = &Window::getGLProcAddress,
        .shaderDirectory = shaders,
        .enableDebugOutput = windowDesc.debugContext,
    });
    if (!renderer)
    {
        return std::unexpected(renderer.error());
    }
    m_renderer = std::move(*renderer);

#if defined(RM_ENABLE_ASSERTS)
    m_reload = std::make_unique<detail::HotReload>(shaders);
    m_bridge = std::make_unique<detail::DeveloperBridge>();
#endif
    m_initialized = true;
    return onInit();
}

#if defined(RM_ENABLE_ASSERTS)
void Application::watchProject(const std::filesystem::path& root)
{
    m_projectReload.reset();
    if (!root.empty())
    {
        m_projectReload = std::make_unique<detail::HotReload>(root);
        m_projectReload->gate.automatic(m_reload->gate.automatic());
    }
}

void Application::requestReload()
{
    m_reload->gate.request();
    if (m_projectReload)
    {
        m_projectReload->gate.request();
    }
}

void Application::processReloads()
{
    const auto& state = m_input.state();
    if (state.isKeyDown(Key::LeftShift) && state.wasKeyPressed(Key::F11))
    {
        const bool enabled = !m_reload->gate.automatic();
        m_reload->gate.automatic(enabled);
        if (m_projectReload)
        {
            m_projectReload->gate.automatic(enabled);
        }
        RM_LOG_INFO("Live", "Automatic reload {}", enabled ? "enabled" : "disabled");
    }
    if (state.isKeyDown(Key::LeftShift) && state.wasKeyPressed(Key::F12))
    {
        requestReload();
    }
    for (const bool project : {false, true})
    {
        auto* watcher = project ? m_projectReload.get() : m_reload.get();
        if (!watcher || !watcher->ready())
        {
            continue;
        }
        const auto start = std::chrono::steady_clock::now();
        ReloadResult result;
        if (project)
        {
            result = onReloadProject();
        }
        else
        {
            result.applied = m_renderer->reloadChangedShaders(&result.failed);
        }
        const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
        const auto id = ++m_reloadBatch;
        m_history[id % m_history.size()] = {id, result, ms, project};
        RM_LOG_INFO("Live", "{} check {} finished, {} applied, {} failed in {:.2f} ms ({})",
                    project ? "Project" : "Shader", id, result.applied, result.failed, ms,
                    watcher->unavailable() ? "watch unavailable, polling" : "watching");
    }
}
#endif

void Application::runFrame()
{
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<float, std::milli>;
    const auto start = Clock::now();
    m_input.state().beginFrame();
#if defined(RM_ENABLE_ASSERTS)
    m_bridge->beginFrame(m_input.state());
#endif
    const PlatformEvents events = m_platform->pollEvents(m_input.state());
    if (events.quitRequested)
    {
        onCloseRequested();
        if (m_quitRequested)
        {
            return;
        }
    }

    float deltaSeconds = m_clock.tick();
#if defined(RM_ENABLE_ASSERTS)
    m_bridge->poll(*this);
    const bool advance = !m_paused || m_step;
    if (m_step)
    {
        deltaSeconds = static_cast<float>(m_fixedStep.stepSeconds());
    }
    const uint32_t steps = m_step ? 1u : m_paused ? 0u : m_fixedStep.advance(deltaSeconds);
    m_step = false;
#else
    const uint32_t steps = m_fixedStep.advance(deltaSeconds);
#endif
    const auto stepSeconds = static_cast<float>(m_fixedStep.stepSeconds());
    for (uint32_t step = 0; step < steps; ++step)
    {
        onFixedUpdate(stepSeconds);
    }
#if defined(RM_ENABLE_ASSERTS)
    if (advance)
    {
        ++m_updates;
        onUpdate(deltaSeconds);
    }
#else
    onUpdate(deltaSeconds);
#endif

#if defined(RM_ENABLE_ASSERTS)
    processReloads();
#endif

    const PixelSize size = m_window->pixelSize();
    if (size.width == 0 || size.height == 0)
    {
        // Minimised: nothing to draw, so avoid spinning the CPU.
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        return;
    }

    FrameView frame{.width = size.width, .height = size.height, .clearColor = m_clearColor};
    onRender(frame);
    if (m_desc.window.surfacePresentation)
    {
        // Hosts rendering into their own views use the overlay for the whole window, including when
        // the scene viewport is hidden or zero-sized. Keep its texture separate from the host UI.
        const bool separateOverlay = frame.output == FrameOutput::Texture;
        const auto layout = detail::compactSurfaceLayout(frame);
        frame.output = FrameOutput::Texture;
        if (layout.internalWidth)
        {
            // The transfer can include a finer document layer. Leave the internal scene height alone.
            auto compact = frame;
            compact.width = layout.internalWidth;
            compact.height = layout.internalHeight;
            compact.settings.aspectRatio = static_cast<float>(compact.width) / static_cast<float>(compact.height);
            m_renderer->render(compact);
            m_compactPixels.resize(size_t{compact.width} * compact.height);
            m_surfaceColumns.resize(layout.output.width);
        }
        else
        {
            m_renderer->render(frame);
        }
        m_surfacePixels.resize(static_cast<size_t>(size.width) * size.height);
        if (separateOverlay)
        {
            m_renderer->beginSurfaceOverlay(size.width, size.height);
            onRenderOverlay();
        }
        const auto readStart = Clock::now();
        auto& transfer = layout.internalWidth ? m_compactPixels : m_surfacePixels;
        const bool ready = separateOverlay ? m_renderer->endSurfaceOverlay(m_surfacePixels)
                                           : m_renderer->readOutput(frame.target, transfer);
        const auto presentStart = Clock::now();
        if (ready && layout.internalWidth)
            detail::expandSurface(layout, m_compactPixels, m_surfacePixels, size.width, m_surfaceColumns);
        if (!ready || !m_window->presentSurface(m_surfacePixels, size))
        {
            // A resize or minimise can invalidate the surface during the UI pass. Drop the old
            // frame and let the next iteration use the new drawable dimensions.
            const PixelSize current = m_window->pixelSize();
            if (current.width != size.width || current.height != size.height)
            {
                return;
            }
            RM_LOG_ERROR("Application", "Surface presentation failed");
            if (!separateOverlay)
            {
                requestQuit();
            }
            else
            {
                // A transient display failure must never discard unsaved editor work.
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        else
        {
            const auto end = Clock::now();
#if defined(RM_ENABLE_ASSERTS)
            m_presentedSize = size;
#endif
            onFramePresented(frame, Milliseconds(end - start).count(), Milliseconds(presentStart - readStart).count(),
                             Milliseconds(end - presentStart).count());
        }
        return;
    }
    m_renderer->render(frame);
    onRenderOverlay();
    const auto presentStart = Clock::now();
    m_window->swapBuffers();
    const auto end = Clock::now();
    onFramePresented(frame, Milliseconds(end - start).count(), 0.0f, Milliseconds(end - presentStart).count());
}

void Application::shutdown()
{
    if (m_initialized)
    {
        onShutdown();
        m_initialized = false;
        RM_LOG_INFO("Application", "Shut down {}", m_desc.name);
    }
#if defined(RM_ENABLE_ASSERTS)
    m_bridge.reset();
    m_projectReload.reset();
    m_reload.reset();
#endif
    m_renderer.reset();
    m_window.reset();
    m_logFile.reset();
    m_platform.reset();
}

} // namespace rm
