// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/Application.cpp
//  Description: Implementation of the shared application lifecycle and frame loop.
// =====================================================================================================================

#include "Engine/Application/Application.h"

#include "Engine/Core/Log.h"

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

constexpr float kShaderCheckSeconds = 0.5f;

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

    m_initialized = true;
    return onInit();
}

void Application::runFrame()
{
    m_input.state().beginFrame();
    const PlatformEvents events = m_platform->pollEvents(m_input.state());
    if (events.quitRequested)
    {
        onCloseRequested();
        if (m_quitRequested)
        {
            return;
        }
    }

    const float deltaSeconds = m_clock.tick();
    const uint32_t steps = m_fixedStep.advance(deltaSeconds);
    const auto stepSeconds = static_cast<float>(m_fixedStep.stepSeconds());
    for (uint32_t step = 0; step < steps; ++step)
    {
        onFixedUpdate(stepSeconds);
    }
    onUpdate(deltaSeconds);

    if constexpr (kShaderHotReload)
    {
        m_secondsSinceShaderCheck += deltaSeconds;
        if (m_secondsSinceShaderCheck >= kShaderCheckSeconds)
        {
            m_secondsSinceShaderCheck = 0.0f;
            m_renderer->reloadChangedShaders();
        }
    }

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
        frame.output = FrameOutput::Texture;
        m_renderer->render(frame);
        m_surfacePixels.resize(static_cast<size_t>(size.width) * size.height);
        if (separateOverlay)
        {
            m_renderer->beginSurfaceOverlay(size.width, size.height);
            onRenderOverlay();
        }
        const bool ready = separateOverlay ? m_renderer->endSurfaceOverlay(m_surfacePixels)
                                           : m_renderer->readOutput(frame.target, m_surfacePixels);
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
        return;
    }
    m_renderer->render(frame);
    onRenderOverlay();
    m_window->swapBuffers();
}

void Application::shutdown()
{
    if (m_initialized)
    {
        onShutdown();
        m_initialized = false;
        RM_LOG_INFO("Application", "Shut down {}", m_desc.name);
    }
    m_renderer.reset();
    m_window.reset();
    m_logFile.reset();
    m_platform.reset();
}

} // namespace rm
