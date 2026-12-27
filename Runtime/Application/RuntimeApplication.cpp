// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.cpp
//  Description: Implementation of the standalone player application.
// =====================================================================================================================

#include "Runtime/Application/RuntimeApplication.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/UI/WorldScreens.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace rm
{

namespace
{

constexpr std::string_view kWindowTitle = "RetroModern Runtime";
// Until the editor's diagnostics panel exists, renderer stats are shown in the window title.
constexpr float kStatsRefreshSeconds = 0.5f;

constexpr std::array kDebugViews{DebugView::None,  DebugView::Wireframe,    DebugView::Normals, DebugView::Uvs,
                                 DebugView::Depth, DebugView::LightingOnly, DebugView::Shadows};

// 0 = the window's resolution.
constexpr std::array<uint32_t, 3> kInternalHeights{0, 480, 240};

struct UpscaleMode
{
    UpscaleFilter filter = UpscaleFilter::Nearest;
    bool integerScaling = false;
    std::string_view name;
};
constexpr std::array kUpscaleModes{
    UpscaleMode{.filter = UpscaleFilter::Nearest, .integerScaling = false, .name = "nearest"},
    UpscaleMode{.filter = UpscaleFilter::Bilinear, .integerScaling = false, .name = "bilinear"},
    UpscaleMode{.filter = UpscaleFilter::Nearest, .integerScaling = true, .name = "integer (nearest)"},
};

constexpr std::array<float, 3> kVertexSnapSteps{0.0f, 1.0f, 2.0f};   // internal pixels; 0 = off
constexpr float kVertexPrecision = 0.01f;                            // metres
constexpr std::array<uint32_t, 3> kColorBits{0, 5, 3};               // per channel; 0 = full colour
constexpr std::array<float, 3> kDepthPrecisions{0.0f, 0.05f, 0.25f}; // metres; 0 = off
constexpr FogSettings kShowcaseFog{.start = 6.0f, .end = 30.0f};

constexpr std::array kTextureFilters{TextureFilter::Trilinear, TextureFilter::Bilinear, TextureFilter::Nearest};

// The value after `current` in `values`; the first one when `current` is the last or not in the list (for example
// after a preset chose a value of its own).
template <typename T, std::size_t N>
T nextValue(const std::array<T, N>& values, const T& current)
{
    const auto found = std::ranges::find(values, current);
    return found == values.end() || std::next(found) == values.end() ? values.front() : *std::next(found);
}

std::string_view textureFilterName(TextureFilter filter)
{
    switch (filter)
    {
    case TextureFilter::Nearest:
        return "nearest";
    case TextureFilter::Bilinear:
        return "bilinear";
    case TextureFilter::Trilinear:
        return "trilinear";
    }
    return "unknown";
}

std::string_view debugViewName(DebugView view)
{
    switch (view)
    {
    case DebugView::None:
        return "normal";
    case DebugView::Wireframe:
        return "wireframe";
    case DebugView::Normals:
        return "normals";
    case DebugView::Uvs:
        return "texture coordinates";
    case DebugView::Depth:
        return "depth";
    case DebugView::LightingOnly:
        return "lighting only";
    case DebugView::Shadows:
        return "shadows";
    }
    return "unknown";
}

// The input action for each entry of renderPresets(), in the same order.
constexpr std::array<std::string_view, 4> kPresetActions{"PresetAuthenticPs1", "PresetEnhancedRetro",
                                                         "PresetModernLowPoly", "PresetPs1Widescreen"};

ApplicationDesc runtimeDesc(bool project, bool native)
{
    ApplicationDesc desc;
    desc.name = "RetroModernRuntime";
    // Native swap avoids the full-window readback. Surface presentation remains the compatibility path.
    desc.window.surfacePresentation = !native;
    desc.window.vsync = !native;
    // Prepare the initial scene before exposing the Windows surface.
    desc.window.hidden = project;
    desc.window.title = std::string(kWindowTitle);
    return desc;
}

} // namespace

RuntimeApplication::RuntimeApplication(std::filesystem::path projectFile, uint32_t profileFrames, bool native,
                                       bool filtered, bool probePresentation)
    : Application(runtimeDesc(!projectFile.empty(), native))
    , m_projectFile(std::move(projectFile))
    , m_profileFrames(profileFrames)
    , m_monitor(filtered)
    , m_settings(modernLowPolyPreset())
    , m_probePresentation(native && probePresentation)
{
}

Result<void> RuntimeApplication::onInit()
{
    if (m_profileFrames) startProfile(m_profileFrames);
    if (!m_projectFile.empty())
    {
        auto result = m_project.start(m_projectFile, renderer());
        if (result)
        {
#if defined(RM_ENABLE_ASSERTS)
            watchProject(std::filesystem::absolute(m_projectFile).parent_path());
#endif
            window().show();
        }
        return result;
    }
    InputMap& map = input().map();
    map.bindAction("Quit", Key::Escape);
    map.bindAction("Quit", GamepadButton::Back);
    map.bindAction("ToggleSky", Key::Space);
    map.bindAction("ToggleSky", GamepadButton::South);
    map.bindAction("ToggleLightingMode", Key::L);
    map.bindAction("ToggleLightingMode", GamepadButton::West);
    map.bindAction("ToggleShadows", Key::K);
    map.bindAction("ToggleShadows", GamepadButton::North);
    map.bindAction("CycleDebugView", Key::Tab);
    map.bindAction("CycleDebugView", GamepadButton::RightShoulder);
    map.bindAction("CycleResolution", Key::R);
    map.bindAction("CycleResolution", GamepadButton::LeftShoulder);
    map.bindAction("CycleUpscale", Key::U);
    map.bindAction("CycleTextureFilter", Key::T);
    map.bindAction("ToggleAffine", Key::A);
    map.bindAction("CycleVertexSnap", Key::V);
    map.bindAction("ToggleVertexPrecision", Key::P);
    map.bindAction("CycleColorDepth", Key::C);
    map.bindAction("ToggleDithering", Key::D);
    map.bindAction("ToggleFog", Key::F);
    map.bindAction("CycleDepthPrecision", Key::Z);
    map.bindAction("PresetAuthenticPs1", Key::Num1);
    map.bindAction("PresetEnhancedRetro", Key::Num2);
    map.bindAction("PresetModernLowPoly", Key::Num3);
    map.bindAction("PresetPs1Widescreen", Key::Num4);
    map.bindAction("SaveScene", Key::F5);
    map.bindAction("LoadScene", Key::F9);

    RM_LOG_INFO("Runtime", "Press 1, 2, 3 or 4 for Authentic PS1, Enhanced Retro, Modern Low-Poly or PS1 Widescreen, "
                           "Space (gamepad A/Cross) to toggle the sky, L (gamepad X/Square) to switch "
                           "per-pixel/per-vertex lighting, K (gamepad Y/Triangle) to toggle shadows, Tab (gamepad "
                           "right shoulder) to cycle debug views, R (gamepad left shoulder) to cycle the internal "
                           "resolution, U to cycle upscaling, T to cycle texture filtering, A to toggle affine "
                           "texture mapping, V to cycle vertex snapping, P to toggle vertex precision, C to cycle "
                           "the colour depth, D to toggle dithering, F to toggle fog, Z to cycle depth precision, "
                           "F5 to save the scene, F9 to load it again, Escape to quit");
    registerSceneTypes(m_types);
    m_scenePath = platform().executableDirectory() / "Scenes" / "Showcase.rmscene";
    if (Result<void> builtins = registerBuiltinResources(renderer(), m_resources); !builtins)
    {
        return builtins;
    }
    if (Result<void> showcase = ShowcaseScene::registerResources(renderer(), m_resources); !showcase)
    {
        return showcase;
    }
    m_showcase.create(m_scene);
    return {};
}

void RuntimeApplication::onFixedUpdate(float stepSeconds)
{
    if (!m_projectFile.empty())
    {
        m_project.fixedUpdate(stepSeconds);
        return;
    }
    m_physics.step(m_scene, m_geometry, m_geometryLibrary, m_terrainLibrary, m_resources, stepSeconds);
}

#if defined(RM_ENABLE_ASSERTS)
Application::LiveWorld RuntimeApplication::liveWorld(bool guest)
{
    if (!guest && m_projectFile.empty()) { return {&m_scene, &m_types, nullptr, "Showcase", &m_resources, m_settings}; }
    auto* world = guest ? m_project.guest() : &m_project;
    if (!world || !world->scripts()) { return {}; }
    return {world->liveScene(), &world->liveTypes(), &world->liveAssets(), std::string(world->sceneName()),
            &world->liveResources(), world->renderSettings()};
}

Application::ReloadResult RuntimeApplication::onReloadProject()
{
    ReloadResult result;
    for (auto* world : {&m_project, m_project.guest()})
    {
        if (world) { result.applied += world->reloadResources(result.failed); }
        if (world && world->scripts())
        {
            result.applied += world->scripts()->reloadChanged(result.failed);
            result.applied += world->scripts()->screens().reloadChanged(result.failed);
        }
    }
    return result;
}
#endif

void RuntimeApplication::onUpdate(float deltaSeconds)
{
    if (input().state().wasKeyPressed(Key::F8))
        m_monitor.toggle();
    if (input().state().wasKeyPressed(Key::F3))
        m_monitor.toggleSubmission();
    if (input().state().wasKeyPressed(Key::F4))
        m_monitor.toggleRenderDetail();
    if (input().state().wasKeyPressed(Key::F6))
        m_monitor.freeze(true);
    else if (input().state().wasKeyPressed(Key::F7))
        m_monitor.freeze();
    m_project.profile(m_profile || (m_monitor.visible() && !m_monitor.frozen()) ? &m_work : nullptr);
    const auto now = std::chrono::steady_clock::now();
    if (m_statsStart == std::chrono::steady_clock::time_point{})
    {
        m_statsStart = now;
    }
    else
    {
        ++m_statsFrames;
    }
    const double elapsed = std::chrono::duration<double>(now - m_statsStart).count();
    if (elapsed >= kStatsRefreshSeconds)
    {
        const double fps = m_statsFrames / elapsed;
        m_statsFrames = 0;
        m_statsStart = now;
        const RendererStats& stats = renderer().stats();
        constexpr double kBytesPerMegabyte = 1024.0 * 1024.0;
        const auto status = m_profile ? std::format("Benchmark {} | {:.1f} ms peak | {} culled | ", m_profile->size(),
                                                     m_peakFrame, stats.culledDraws) : "F8 Monitor / F4 Render | ";
        m_peakFrame = 0;
        window().setTitle(std::format("{} | {:.1f} FPS | {}{:.2f} ms render CPU | {:.2f} ms GPU | {} draws | {:.1f}k triangles | {:.0f} MB",
                                      kWindowTitle, fps, status, stats.cpuMilliseconds, stats.gpuMilliseconds, stats.drawCalls,
                                      static_cast<double>(stats.triangles) / 1000.0,
                                      static_cast<double>(stats.textureBytes + stats.bufferBytes) / kBytesPerMegabyte));
    }
    if (!m_projectFile.empty())
    {
        const PixelSize size = window().pixelSize();
        const InputState& state = input().state();
        const auto pointer = scriptPointerAt(m_project.renderSettings(), size.width, size.height,
                                             state.mousePosition() * window().pixelDensity(),
                                             state.isMouseButtonDown(MouseButton::Left));
        if (const auto ready = m_project.update(deltaSeconds, state, pointer))
            resumeAfterSceneLoad(*ready);
        if (m_relativeMouse != m_project.wantsRelativeMouse())
        {
            m_relativeMouse = !m_relativeMouse;
            window().setMouseCaptured(m_relativeMouse);
        }
        return;
    }
    m_showcase.update(m_scene, deltaSeconds);
    m_physics.interpolate(m_scene, fixedStepAlpha());
    RenderSettings& settings = m_settings;
    SceneEnvironment& environment = m_scene.environment();
    if (input().wasActionPressed("Quit"))
    {
        requestQuit();
    }
    const std::span<const RenderPresetInfo> presets = renderPresets();
    RM_ASSERT(presets.size() == kPresetActions.size(), "Every render preset needs an input action");
    for (std::size_t index = 0; index < presets.size(); ++index)
    {
        const RenderPresetInfo& preset = presets[index];
        if (input().wasActionPressed(kPresetActions[index]))
        {
            // The debug view is not part of a preset; keep the current one.
            RenderSettings chosen = preset.settings();
            chosen.debugView = settings.debugView;
            settings = chosen;
            RM_LOG_INFO("Runtime", "Render preset: {}", preset.name);
        }
    }
    if (input().wasActionPressed("SaveScene"))
    {
        if (Result<void> saved = saveScene(m_scenePath, m_scene, m_types); saved)
        {
            RM_LOG_INFO("Runtime", "Saved the scene to {}", m_scenePath.string());
        }
        else
        {
            RM_LOG_ERROR("Runtime", "Could not save the scene: {}", saved.error().message);
        }
    }
    if (input().wasActionPressed("LoadScene"))
    {
        if (Result<void> loaded = loadScene(m_scenePath, m_types, m_scene); loaded)
        {
            RM_LOG_INFO("Runtime", "Loaded the scene from {}", m_scenePath.string());
        }
        else
        {
            RM_LOG_ERROR("Runtime", "Could not load the scene: {}", loaded.error().message);
        }
    }
    if (input().wasActionPressed("ToggleSky"))
    {
        if (environment.sky)
        {
            environment.sky.reset();
        }
        else
        {
            environment.sky = SkySettings{};
        }
        RM_LOG_INFO("Runtime", "Sky {}", environment.sky ? "shown" : "hidden (plain background, neutral light)");
    }
    if (input().wasActionPressed("ToggleLightingMode"))
    {
        settings.lightingMode =
            settings.lightingMode == LightingMode::PerPixel ? LightingMode::PerVertex : LightingMode::PerPixel;
        RM_LOG_INFO("Runtime", "Lighting: {}",
                    settings.lightingMode == LightingMode::PerPixel ? "per pixel" : "per vertex");
    }
    if (input().wasActionPressed("ToggleShadows"))
    {
        if (settings.shadows)
        {
            settings.shadows.reset();
        }
        else
        {
            settings.shadows = ShadowSettings{};
        }
        RM_LOG_INFO("Runtime", "Shadows {}", settings.shadows ? "on" : "off");
    }
    if (input().wasActionPressed("CycleDebugView"))
    {
        settings.debugView = nextValue(kDebugViews, settings.debugView);
        RM_LOG_INFO("Runtime", "View: {}", debugViewName(settings.debugView));
    }
    if (input().wasActionPressed("CycleResolution"))
    {
        settings.internalHeight = nextValue(kInternalHeights, settings.internalHeight);
        RM_LOG_INFO("Runtime", "Internal resolution: {}",
                    settings.internalHeight == 0 ? std::string("window")
                                                 : std::format("{} pixels tall", settings.internalHeight));
    }
    if (input().wasActionPressed("CycleUpscale"))
    {
        const auto current = std::ranges::find_if(
            kUpscaleModes, [&settings](const UpscaleMode& mode)
            { return mode.filter == settings.upscaleFilter && mode.integerScaling == settings.integerScaling; });
        const UpscaleMode& next = current == kUpscaleModes.end() || std::next(current) == kUpscaleModes.end()
                                      ? kUpscaleModes.front()
                                      : *std::next(current);
        settings.upscaleFilter = next.filter;
        settings.integerScaling = next.integerScaling;
        RM_LOG_INFO("Runtime", "Upscaling: {}", next.name);
    }
    if (input().wasActionPressed("CycleTextureFilter"))
    {
        settings.textureFilter = nextValue(kTextureFilters, settings.textureFilter);
        RM_LOG_INFO("Runtime", "Texture filtering: {}", textureFilterName(settings.textureFilter));
    }
    if (input().wasActionPressed("ToggleAffine"))
    {
        settings.affineTextureMapping = settings.affineTextureMapping > 0.0f ? 0.0f : 1.0f;
        RM_LOG_INFO("Runtime", "Texture mapping: {}",
                    settings.affineTextureMapping > 0.0f ? "affine" : "perspective-correct");
    }
    if (input().wasActionPressed("CycleVertexSnap"))
    {
        settings.vertexSnapPixels = nextValue(kVertexSnapSteps, settings.vertexSnapPixels);
        RM_LOG_INFO("Runtime", "Vertex snapping: {}",
                    settings.vertexSnapPixels == 0.0f ? std::string("off")
                                                      : std::format("{} internal pixels", settings.vertexSnapPixels));
    }
    if (input().wasActionPressed("ToggleVertexPrecision"))
    {
        settings.vertexPrecision = settings.vertexPrecision > 0.0f ? 0.0f : kVertexPrecision;
        RM_LOG_INFO("Runtime", "Vertex precision: {}",
                    settings.vertexPrecision > 0.0f ? std::format("{} m", settings.vertexPrecision)
                                                    : std::string("full"));
    }
    if (input().wasActionPressed("CycleColorDepth"))
    {
        settings.colorBitsPerChannel = nextValue(kColorBits, settings.colorBitsPerChannel);
        RM_LOG_INFO("Runtime", "Colour depth: {}",
                    settings.colorBitsPerChannel == 0
                        ? std::string("full")
                        : std::format("{} bits per channel", settings.colorBitsPerChannel));
    }
    if (input().wasActionPressed("ToggleDithering"))
    {
        settings.dithering = !settings.dithering;
        RM_LOG_INFO("Runtime", "Dithering {}", settings.dithering ? "on" : "off");
    }
    if (input().wasActionPressed("ToggleFog"))
    {
        if (environment.fog)
        {
            environment.fog.reset();
        }
        else
        {
            environment.fog = kShowcaseFog;
        }
        RM_LOG_INFO("Runtime", "Fog {}", environment.fog ? "on" : "off");
    }
    if (input().wasActionPressed("CycleDepthPrecision"))
    {
        settings.depthPrecision = nextValue(kDepthPrecisions, settings.depthPrecision);
        RM_LOG_INFO("Runtime", "Depth precision: {}",
                    settings.depthPrecision == 0.0f ? std::string("full")
                                                    : std::format("{} m", settings.depthPrecision));
    }
}

void RuntimeApplication::onRender(FrameView& frame)
{
    if (!m_projectFile.empty())
    {
        m_project.render(frame, renderer(), input().state(), fixedStepAlpha(), window().pixelDensity());
    }
    else
    {
        frame.settings = m_settings;
        m_geometry.update(m_scene, renderer(), m_resources, m_geometryLibrary, m_terrainLibrary);
        m_sceneRenderer.buildFrame(m_scene, m_resources, frame);
        frame.grid = GridSettings{};
    }
    m_monitor.draw(frame, renderer());
}

void RuntimeApplication::startProfile(uint32_t capacity)
{
    m_work = {};
    m_peakFrame = 0;
    m_profile = std::make_unique<RuntimeProfile>(capacity);
    m_project.profile(&m_work);
    RM_LOG_INFO("Runtime", "Benchmarking up to {} frames.", capacity);
}

void RuntimeApplication::finishProfile()
{
    m_project.profile(nullptr);
    if (!m_profile || !m_profile->size())
    {
        m_profile.reset();
        return;
    }
    const auto stamp =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
            .count();
    const auto base = platform().executableDirectory() / "Logs" / std::format("Profile-{}", stamp);
    RM_LOG_INFO("Runtime", "Writing {} frames to {}.csv and .txt", m_profile->size(), pathToUtf8(base));
    const auto result = m_profile->write(base, renderer().info());
    m_profile.reset();
    if (!result)
        RM_LOG_ERROR("Runtime", "Cannot write profile: {}", result.error().message);
}

void RuntimeApplication::onFramePresented(const FrameView& frame, float total, float readback, float present)
{
    if (m_probePresentation)
    {
        if (window().clientStayedBlack())
        {
            if (++m_blackFrames >= 4)
            {
                RM_LOG_WARN("Runtime",
                            "Native presentation left the window black on {}. Restarting with surface presentation.",
                            renderer().info().device);
                m_surfaceFallback = true;
                m_probePresentation = false;
                requestQuit();
            }
        }
        else if (window().clientShowsFrame())
        {
            RM_LOG_INFO("Runtime", "Presenting natively on {}.", renderer().info().device);
            m_probePresentation = false;
        }
    }
    const auto& stats = renderer().stats(frame.target);
    const std::string_view scene = m_projectFile.empty() ? std::string_view{"Showcase"} : m_project.sceneName();
    m_monitor.present(frame, stats, m_work, scene, total, readback, present);
    if (m_profile)
    {
        m_peakFrame = std::max(m_peakFrame, total);
        m_profile->record(frame, stats, m_work, scene, total, readback, present);
        if (m_profile->full())
        {
            finishProfile();
            if (m_profileFrames)
                requestQuit();
        }
    }
    m_work = {};
}

void RuntimeApplication::onShutdown()
{
    finishProfile();
    m_project.stop();
}

} // namespace rm
