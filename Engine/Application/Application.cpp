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
#include <thread>
#include <utility>

namespace rm
{

namespace
{

#if defined(RM_ENABLE_ASSERTS)
constexpr bool kDebugGraphics = true;
#else
constexpr bool kDebugGraphics = false;
#endif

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

    Result<std::unique_ptr<Renderer>> renderer = Renderer::create(RendererDesc{
        .loadProc = &Window::getGLProcAddress,
        .shaderDirectory = executableDirectory / "Shaders",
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
        requestQuit();
        return;
    }

    const float deltaSeconds = m_clock.tick();
    const uint32_t steps = m_fixedStep.advance(deltaSeconds);
    const auto stepSeconds = static_cast<float>(m_fixedStep.stepSeconds());
    for (uint32_t step = 0; step < steps; ++step)
    {
        onFixedUpdate(stepSeconds);
    }
    onUpdate(deltaSeconds);

    const PixelSize size = m_window->pixelSize();
    if (size.width == 0 || size.height == 0)
    {
        // Minimised: nothing to draw, so avoid spinning the CPU.
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        return;
    }

    FrameView frame{.width = size.width, .height = size.height, .clearColor = m_clearColor};
    onRender(frame);
    m_renderer->render(frame);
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
