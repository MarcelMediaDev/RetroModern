// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Renderer/RendererGpuTests.cpp
//  Description: GPU tests ([gpu]): create a hidden window with an OpenGL 4.5 debug context, start the renderer,
//               load shaders (including the error-shader fallback), create meshes, textures and materials, and
//               render frames (with and without the floor grid, sky, lights, shadows, debug views and retro effects)
//               without any driver errors, check the frame statistics and retro colour output, and reload edited
//               shaders.
// =====================================================================================================================

#include "Editor/Assets/Thumbnails.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/MaterialSerializer.h"
#include "Tests/TestFonts.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glad/glad.h>
#include <glm/gtc/color_space.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>

namespace
{

struct GpuContext
{
    std::unique_ptr<rm::Platform> platform;
    std::unique_ptr<rm::Window> window;
    std::unique_ptr<rm::Renderer> renderer;
};

GpuContext createContext(const std::filesystem::path& shaderDirectory = RM_TEST_SHADER_DIR)
{
    GpuContext context;
    auto platform = rm::Platform::initialize();
    REQUIRE(platform.has_value());
    context.platform = std::move(*platform);

    auto window = rm::Window::create(rm::WindowDesc{
        .title = "RetroModern GPU test", .width = 320, .height = 240, .hidden = true, .debugContext = true});
    REQUIRE(window.has_value());
    context.window = std::move(*window);

    auto renderer = rm::Renderer::create(rm::RendererDesc{
        .loadProc = &rm::Window::getGLProcAddress,
        .shaderDirectory = shaderDirectory,
        .enableDebugOutput = true,
    });
    REQUIRE(renderer.has_value());
    context.renderer = std::move(*renderer);
    return context;
}

rm::MaterialHandle makeMaterial(GpuContext& context, const rm::MaterialDesc& desc)
{
    const auto material = context.renderer->createMaterial(desc);
    REQUIRE(material.has_value());
    return *material;
}

struct FrameOptions
{
    uint32_t width = 320;
    uint32_t height = 240;
    std::optional<rm::GridSettings> grid;
    std::optional<rm::SkySettings> sky;
    std::span<const rm::Light> lights;
    rm::RenderSettings settings;
};

void renderFrame(GpuContext& context, std::span<const rm::DrawItem> draws, const FrameOptions& options = {})
{
    rm::InputState input;
    context.platform->pollEvents(input);
    rm::FrameView frame{.width = options.width,
                        .height = options.height,
                        .clearColor = {0.1f, 0.1f, 0.1f, 1.0f},
                        .draws = draws,
                        .grid = options.grid,
                        .sky = options.sky,
                        .lights = options.lights,
                        .settings = options.settings};
    frame.camera.position = {0.0f, 2.0f, 5.0f};
    frame.camera.lookAt({0.0f, 0.0f, 0.0f});
    context.renderer->render(frame);
    context.window->swapBuffers();
}

// Renders `frame` (320 x 240) and returns the window's RGBA8 pixels, bottom row first.
std::vector<uint8_t> renderAndRead(GpuContext& context, const rm::FrameView& frame)
{
    rm::InputState input;
    context.platform->pollEvents(input);
    context.renderer->render(frame);
    std::vector<uint8_t> pixels(std::size_t{320} * 240 * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, 320, 240, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    context.window->swapBuffers();
    return pixels;
}

// Every pixel's colour channels are within 1 of `value`.
bool allColorChannelsNear(std::span<const uint8_t> pixels, int value)
{
    for (std::size_t index = 0; index < pixels.size(); ++index)
    {
        if (index % 4 != 3 && std::abs(static_cast<int>(pixels[index]) - value) > 1)
        {
            return false;
        }
    }
    return true;
}

std::size_t countErrors(const rm::test::LogCapture& capture, std::string_view category)
{
    return static_cast<std::size_t>(
        std::ranges::count_if(capture.messages, [category](const rm::test::CapturedMessage& message)
                              { return message.level >= rm::LogLevel::Error && message.category == category; }));
}

void writeFile(const std::filesystem::path& path, std::string_view text)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

// Rewrites a file and moves its write time forward, so the change is seen even within the file system's clock tick.
void editFile(const std::filesystem::path& path, std::string_view text)
{
    const std::filesystem::file_time_type previous = std::filesystem::last_write_time(path);
    writeFile(path, text);
    std::filesystem::last_write_time(path, previous + std::chrono::seconds(1));
}

constexpr std::string_view kTintVertex = "#version 450 core\n"
                                         "layout(location = RM_ATTRIB_POSITION) in vec3 aPosition;\n"
                                         "void main() { gl_Position = vec4(aPosition, 1.0); }\n";
constexpr std::string_view kTintFragment = "#version 450 core\n"
                                           "#include \"Parts/Tint.glsl\"\n"
                                           "out vec4 outColor;\n"
                                           "void main() { outColor = tint(); }\n";

} // namespace

TEST_CASE("Renderer starts on an OpenGL 4.5 core context", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::RendererInfo& info = context.renderer->info();
    CHECK(info.majorVersion * 10 + info.minorVersion >= 45);
    CHECK_FALSE(info.device.empty());
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws primitives with shaders that use includes", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto sphere = context.renderer->createMesh(rm::primitives::sphere());
    const auto cylinder = context.renderer->createMesh(rm::primitives::cylinder());
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 4));
    REQUIRE(cube.has_value());
    REQUIRE(sphere.has_value());
    REQUIRE(cylinder.has_value());
    REQUIRE(plane.has_value());

    const auto texture = context.renderer->createTexture(
        rm::TextureData{.width = 2, .height = 2, .pixels = std::vector<uint8_t>(2 * 2 * 4, 200)});
    REQUIRE(texture.has_value());
    const std::array materials{
        makeMaterial(context, {.shader = *shader, .baseColor = {1.0f, 0.5f, 0.2f, 1.0f}}),
        makeMaterial(context, {.shader = *shader, .baseColorTexture = *texture}),
        makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None}),
    };

    // More draws than the initial object-uniform capacity, to exercise buffer growth.
    std::vector<rm::DrawItem> draws;
    for (std::size_t index = 0; index < 100; ++index)
    {
        const std::array meshes{*cube, *sphere, *cylinder};
        const glm::vec3 offset{static_cast<float>(index % 10) - 5.0f, 0.5f, -static_cast<float>(index / 10)};
        draws.push_back({meshes[index % meshes.size()], materials[(index / 3) % materials.size()],
                         glm::translate(glm::mat4(1.0f), offset)});
    }
    draws.push_back({*plane, materials[1], glm::mat4(1.0f)});

    renderFrame(context, draws);
    renderFrame(context, draws);
    renderFrame(context, {});
    renderFrame(context, draws, {.width = 200, .height = 120}); // Resizes the scene target.

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws the floor grid over and without scene objects", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 2));
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(shader.has_value());
    REQUIRE(plane.has_value());
    REQUIRE(cube.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*plane, material, glm::mat4(1.0f)},
                           rm::DrawItem{*cube, material, glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})}};

    renderFrame(context, draws, {.grid = rm::GridSettings{}});
    renderFrame(context, {}, {.grid = rm::GridSettings{.cellSize = 0.5f, .majorLineEvery = 1, .fadeDistance = 5.0f}});
    renderFrame(context, draws); // Grid switched off again.

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws the sky behind objects and under the grid", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    const std::array draws{rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader}), glm::mat4(1.0f)}};

    renderFrame(context, draws, {.grid = rm::GridSettings{}, .sky = rm::SkySettings{}});
    renderFrame(context, {}, {.sky = rm::SkySettings{.sunDirection = {0.0f, -0.3f, 1.0f}, .haze = 0.0f}}); // night
    renderFrame(context, draws,
                {.width = 160, .height = 90, .sky = rm::SkySettings{.sunDirection = {1.0f, 0.02f, 0.0f}}});
    renderFrame(context, draws); // Sky switched off again.

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer lights objects with every light type in both lighting modes", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto sphere = context.renderer->createMesh(rm::primitives::sphere());
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 4));
    REQUIRE(shader.has_value());
    REQUIRE(sphere.has_value());
    REQUIRE(plane.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*plane, material, glm::mat4(1.0f)},
                           rm::DrawItem{*sphere, material, glm::translate(glm::mat4(1.0f), {0.0f, 1.0f, 0.0f})}};
    const std::array lights{
        rm::Light{.type = rm::LightType::Directional, .direction = {1.0f, -1.0f, 0.0f}, .intensity = 2.0f},
        rm::Light{.type = rm::LightType::Point, .position = {1.0f, 1.5f, 1.0f}, .intensity = 10.0f},
        rm::Light{.type = rm::LightType::Spot, .position = {0.0f, 4.0f, 0.0f}, .intensity = 40.0f},
        // A zero-radius cone and a light at the shaded point are valid edge cases.
        rm::Light{.type = rm::LightType::Spot, .innerConeAngle = 0.0f, .outerConeAngle = 0.0f},
        rm::Light{.type = rm::LightType::Point, .position = {0.0f, 0.0f, 0.0f}},
    };

    for (const rm::LightingMode mode : {rm::LightingMode::PerPixel, rm::LightingMode::PerVertex})
    {
        renderFrame(context, draws, {.lights = lights, .settings = {.lightingMode = mode}});
        renderFrame(context, draws, {.sky = rm::SkySettings{}, .lights = lights, .settings = {.lightingMode = mode}});
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Lights beyond the per-frame limit are ignored with one warning", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const std::vector<rm::Light> lights(rm::kMaxLights + 4, rm::Light{.position = {0.0f, 2.0f, 0.0f}});

    renderFrame(context, {}, {.lights = lights});
    renderFrame(context, {}, {.lights = lights});
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws sun and spot shadows in both lighting modes", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 10));
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(plane.has_value());
    const std::array draws{
        rm::DrawItem{*plane, makeMaterial(context, {.shader = *shader}), glm::mat4(1.0f)},
        rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None}),
                     glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})},
    };
    const std::array lights{
        rm::Light{
            .type = rm::LightType::Spot, .position = {1.0f, 4.0f, 0.0f}, .intensity = 40.0f, .castsShadows = true},
        rm::Light{.type = rm::LightType::Spot,
                  .position = {-1.0f, 3.0f, 1.0f},
                  .direction = {0.3f, -1.0f, 0.0f},
                  .intensity = 20.0f,
                  .outerConeAngle = 1.2f,
                  .castsShadows = true},
        // Only spot lights cast shadows; the flag is ignored here.
        rm::Light{
            .type = rm::LightType::Point, .position = {0.0f, 2.0f, 2.0f}, .intensity = 5.0f, .castsShadows = true},
    };

    for (const rm::LightingMode mode : {rm::LightingMode::PerPixel, rm::LightingMode::PerVertex})
    {
        for (const bool soft : {true, false})
        {
            const rm::ShadowSettings shadows{.soft = soft};
            const rm::RenderSettings settings{.lightingMode = mode, .shadows = shadows};
            renderFrame(context, draws, {.lights = lights, .settings = settings});
            renderFrame(context, draws, {.sky = rm::SkySettings{}, .lights = lights, .settings = settings});
        }
    }
    // Night (no sun shadow pass), changed resolutions, no draws, and shadows switched off again.
    renderFrame(context, draws,
                {.sky = rm::SkySettings{.sunDirection = {0.0f, -0.3f, 1.0f}},
                 .lights = lights,
                 .settings = {.shadows = rm::ShadowSettings{}}});
    renderFrame(context, draws, {.settings = {.shadows = rm::ShadowSettings{.resolution = 256, .distance = 5.0f}}});
    renderFrame(context, draws, {.settings = {.shadows = rm::ShadowSettings{.resolution = 4096}}});
    renderFrame(context, {}, {.lights = lights, .settings = {.shadows = rm::ShadowSettings{}}});
    renderFrame(context, draws, {.lights = lights});

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Shadow-casting spot lights beyond the limit light without shadows, with one warning", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const std::vector<rm::Light> lights(
        rm::kMaxShadowedSpotLights + 2,
        rm::Light{.type = rm::LightType::Spot, .position = {0.0f, 3.0f, 0.0f}, .castsShadows = true});

    const auto shadowWarnings = [&capture]
    {
        return std::ranges::count_if(capture.messages, [](const rm::test::CapturedMessage& message)
        {
            return message.level == rm::LogLevel::Warn && message.category == "Renderer" &&
                   message.text.contains("spot lights cast shadows");
        });
    };
    renderFrame(context, {}, {.lights = lights});
    CHECK(shadowWarnings() == 0);
    renderFrame(context, {}, {.lights = lights, .settings = {.shadows = rm::ShadowSettings{}}});
    CHECK(shadowWarnings() == 1);
    renderFrame(context, {}, {.lights = lights, .settings = {.shadows = rm::ShadowSettings{}}});
    renderFrame(context, {}, {.lights = lights});
    CHECK(shadowWarnings() == 1);

    // A cold NVIDIA shader cache can emit GL performance messages during the first draw.
    const auto recompiles = std::ranges::count_if(capture.messages, [](const rm::test::CapturedMessage& message)
    {
        return message.level == rm::LogLevel::Warn && message.category == "GL" &&
               message.text.starts_with("[131218] Program/shader state performance warning:") &&
               message.text.contains("is being recompiled based on GL state");
    });
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1 + static_cast<std::size_t>(recompiles));
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws every debug view in both lighting modes", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto sphere = context.renderer->createMesh(rm::primitives::sphere());
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 4));
    REQUIRE(shader.has_value());
    REQUIRE(sphere.has_value());
    REQUIRE(plane.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*plane, material, glm::mat4(1.0f)},
                           rm::DrawItem{*sphere, material, glm::translate(glm::mat4(1.0f), {0.0f, 1.0f, 0.0f})}};
    const std::array lights{rm::Light{
        .type = rm::LightType::Spot, .position = {0.0f, 4.0f, 0.0f}, .intensity = 40.0f, .castsShadows = true}};

    for (const rm::LightingMode mode : {rm::LightingMode::PerPixel, rm::LightingMode::PerVertex})
    {
        for (const rm::DebugView view :
             {rm::DebugView::None, rm::DebugView::Wireframe, rm::DebugView::Normals, rm::DebugView::Uvs,
              rm::DebugView::Depth, rm::DebugView::LightingOnly, rm::DebugView::Shadows})
        {
            renderFrame(context, draws,
                        {.grid = rm::GridSettings{},
                         .sky = rm::SkySettings{},
                         .lights = lights,
                         .settings = {.lightingMode = mode, .shadows = rm::ShadowSettings{}, .debugView = view}});
            // No shadows, sky or lights.
            renderFrame(context, draws, {.settings = {.lightingMode = mode, .debugView = view}});
        }
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Renderer stats count draws, triangles, shadow passes and memory", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const rm::MeshData cubeData = rm::primitives::cube();
    const rm::MeshData planeData = rm::primitives::plane(10.0f, 2);
    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(cubeData);
    const auto plane = context.renderer->createMesh(planeData);
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(plane.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*plane, material, glm::mat4(1.0f)},
                           rm::DrawItem{*cube, material, glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})}};
    const uint64_t drawTriangles = (cubeData.indices.size() + planeData.indices.size()) / 3;
    const rm::RendererStats& stats = context.renderer->stats();

    renderFrame(context, draws);
    CHECK(stats.drawCalls == 2);
    CHECK(stats.triangles == drawTriangles);
    CHECK(stats.shadowMapPasses == 0);
    CHECK(stats.cpuMilliseconds > 0.0f);

    renderFrame(context, draws, {.grid = rm::GridSettings{}, .sky = rm::SkySettings{}});
    CHECK(stats.drawCalls == 4);
    CHECK(stats.triangles == drawTriangles + 2 + 1); // grid quad and sky triangle

    renderFrame(context, draws, {.settings = {.shadows = rm::ShadowSettings{}}}); // the neutral sun casts shadows
    CHECK(stats.shadowMapPasses == 1);
    CHECK(stats.drawCalls == 4);
    CHECK(stats.triangles == drawTriangles * 2);

    renderFrame(context, draws, {.settings = {.debugView = rm::DebugView::Wireframe}});
    CHECK(stats.drawCalls == 4);
    renderFrame(
        context, draws,
        {.grid = rm::GridSettings{}, .sky = rm::SkySettings{}, .settings = {.debugView = rm::DebugView::Normals}});
    CHECK(stats.drawCalls == 2); // data views hide the sky and grid

    const uint64_t texturesBefore = stats.textureBytes;
    const uint64_t buffersBefore = stats.bufferBytes;
    REQUIRE(context.renderer
                ->createTexture(rm::TextureData{.width = 4, .height = 4, .pixels = std::vector<uint8_t>(4 * 4 * 4, 0)})
                .has_value());
    REQUIRE(context.renderer->createMesh(cubeData).has_value());
    renderFrame(context, draws);
    CHECK(stats.textureBytes == texturesBefore + (4 * 4 + 2 * 2 + 1) * 4); // all mip levels
    CHECK(stats.bufferBytes ==
          buffersBefore + cubeData.vertices.size() * sizeof(rm::Vertex) + cubeData.indices.size() * sizeof(uint32_t));

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer stats report GPU time per pass a few frames later", "[gpu][renderer]")
{
    GpuContext context = createContext();
    const rm::RendererStats& stats = context.renderer->stats();
    for (int frame = 0; frame < 60 && stats.gpuMilliseconds <= 0.0f; ++frame)
    {
        renderFrame(context, {}, {.sky = rm::SkySettings{}});
    }
    REQUIRE(stats.gpuMilliseconds > 0.0f);
    float passTotal = 0.0f;
    for (const float pass : stats.passGpuMilliseconds)
    {
        CHECK(pass >= 0.0f);
        passTotal += pass;
    }
    CHECK(passTotal == Catch::Approx(stats.gpuMilliseconds).epsilon(1e-3));
}

TEST_CASE("Renderer draws at internal resolutions with every upscale and texture filter", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto texture = context.renderer->createTexture(
        rm::TextureData{.width = 4, .height = 4, .pixels = std::vector<uint8_t>(4 * 4 * 4, 200)});
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(texture.has_value());
    const std::array draws{
        rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader, .baseColorTexture = *texture}), glm::mat4(1.0f)}};

    for (const uint32_t height : {0u, 120u, 240u, 480u}) // 480 is taller than the 240-pixel window
    {
        for (const std::optional<float> aspect : {std::optional<float>{}, std::optional<float>{4.0f / 3.0f},
                                                  std::optional<float>{2.0f}, std::optional<float>{0.5f}})
        {
            for (const rm::UpscaleFilter upscale : {rm::UpscaleFilter::Nearest, rm::UpscaleFilter::Bilinear})
            {
                for (const rm::TextureFilter filter :
                     {rm::TextureFilter::Nearest, rm::TextureFilter::Bilinear, rm::TextureFilter::Trilinear})
                {
                    for (const bool integer : {false, true})
                    {
                        renderFrame(context, draws,
                                    {.grid = rm::GridSettings{},
                                     .sky = rm::SkySettings{},
                                     .settings = {.internalHeight = height,
                                                  .aspectRatio = aspect,
                                                  .upscaleFilter = upscale,
                                                  .integerScaling = integer,
                                                  .textureFilter = filter,
                                                  .shadows = rm::ShadowSettings{}}});
                    }
                }
            }
        }
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Renderer draws with affine textures, vertex snapping and precision in every view", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto texture = context.renderer->createTexture(
        rm::TextureData{.width = 2, .height = 2, .pixels = std::vector<uint8_t>(2 * 2 * 4, 128)});
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(texture.has_value());
    // A cube around the camera has vertices behind it, which snapping must leave alone.
    const std::array draws{
        rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader, .baseColorTexture = *texture}), glm::mat4(1.0f)},
        rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None}),
                     glm::scale(glm::mat4(1.0f), glm::vec3(20.0f))}};

    for (const float affine : {0.0f, 0.5f, 1.0f})
    {
        for (const float snap : {0.0f, 1.0f, 3.0f})
        {
            for (const float precision : {0.0f, 0.01f})
            {
                for (const rm::DebugView view : {rm::DebugView::None, rm::DebugView::Wireframe, rm::DebugView::Uvs})
                {
                    renderFrame(context, draws,
                                {.settings = {.internalHeight = 120,
                                              .affineTextureMapping = affine,
                                              .vertexSnapPixels = snap,
                                              .vertexPrecision = precision,
                                              .shadows = rm::ShadowSettings{},
                                              .debugView = view}});
                }
            }
        }
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Renderer draws with every colour depth and dithering", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::RendererStats& stats = context.renderer->stats();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    const std::array draws{rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader}), glm::mat4(1.0f)}};

    renderFrame(context, draws, {.settings = {.internalHeight = 120}});
    const uint64_t withoutPost = stats.textureBytes;
    for (const uint32_t bits : {0u, 1u, 5u, 8u})
    {
        for (const bool dithering : {false, true})
        {
            for (const rm::DebugView view : {rm::DebugView::None, rm::DebugView::Depth})
            {
                renderFrame(context, draws,
                            {.sky = rm::SkySettings{},
                             .settings = {.internalHeight = 120,
                                          .colorBitsPerChannel = bits,
                                          .dithering = dithering,
                                          .debugView = view}});
            }
        }
    }
    CHECK(stats.textureBytes == withoutPost + 160 * 120 * 4); // the retro colour target
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("The retro colour pass quantises and dithers the image", "[gpu][renderer]")
{
    GpuContext context = createContext();
    // The clear colour, linear 0.1, is 0.349 when display-encoded.
    const auto renderSettings = [&context](const rm::RenderSettings& settings)
    {
        return renderAndRead(context, rm::FrameView{
                                          .width = 320,
                                          .height = 240,
                                          .clearColor = {0.1f, 0.1f, 0.1f, 1.0f},
                                          .settings = settings,
                                      });
    };

    // 2 bits: steps of 1/3; 0.349 rounds to 1/3 (85).
    const std::vector<uint8_t> quantized = renderSettings({.colorBitsPerChannel = 2});
    CHECK(allColorChannelsNear(quantized, 85));

    // 1 bit dithered: black and white pixels, about 35 % white in every 4x4 block.
    const std::vector<uint8_t> dithered = renderSettings({.colorBitsPerChannel = 1, .dithering = true});
    int white = 0;
    for (uint32_t y = 0; y < 4; ++y)
    {
        for (uint32_t x = 0; x < 4; ++x)
        {
            const uint8_t red = dithered[(y * 320 + x) * 4];
            CHECK((red == 0 || red == 255));
            white += red == 255 ? 1 : 0;
        }
    }
    CHECK((white == 5 || white == 6));
}

TEST_CASE("Frames can render into the output texture, whatever state other code left behind", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    CHECK(context.renderer->outputTexture() == 0);

    // The window frame's clear colour, linear 0.1, is 89 when display-encoded.
    rm::InputState input;
    context.platform->pollEvents(input);
    context.renderer->render(rm::FrameView{.width = 320, .height = 240, .clearColor = {0.1f, 0.1f, 0.1f, 1.0f}});

    // State an editor UI pass could leave behind.
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, 1, 1);
    glEnable(GL_BLEND);
    glColorMask(GL_TRUE, GL_FALSE, GL_TRUE, GL_TRUE);
    context.renderer->render(rm::FrameView{.width = 64,
                                           .height = 32,
                                           .clearColor = {1.0f, 1.0f, 1.0f, 1.0f},
                                           .settings = {.internalHeight = 16},
                                           .output = rm::FrameOutput::Texture});
    const auto texture = static_cast<GLuint>(context.renderer->outputTexture());
    REQUIRE(texture != 0);

    GLint width = 0;
    GLint height = 0;
    glGetTextureLevelParameteriv(texture, 0, GL_TEXTURE_WIDTH, &width);
    glGetTextureLevelParameteriv(texture, 0, GL_TEXTURE_HEIGHT, &height);
    CHECK(width == 64);
    CHECK(height == 32);
    std::vector<uint8_t> image(std::size_t{64} * 32 * 4);
    glGetTextureImage(texture, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(image.size()), image.data());
    CHECK(allColorChannelsNear(image, 255));

    std::vector<uint8_t> window(std::size_t{320} * 240 * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, 320, 240, GL_RGBA, GL_UNSIGNED_BYTE, window.data());
    CHECK(allColorChannelsNear(window, 89));
    context.window->swapBuffers();
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Window overlay survives a hidden viewport and resizes separately from scene textures", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    auto& renderer = *context.renderer;
    renderer.render(rm::FrameView{.width = 0, .height = 0, .output = rm::FrameOutput::Texture});
    renderer.beginSurfaceOverlay(64, 32);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, 64, 16);
    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    std::vector<uint32_t> pixels(64 * 32);
    REQUIRE(renderer.endSurfaceOverlay(pixels));
    CHECK(pixels.front() == 0xffff0000u);
    CHECK(pixels.back() != pixels.front());
    CHECK(renderer.outputTexture() == 0);

    renderer.render(rm::FrameView{.width = 16, .height = 16, .output = rm::FrameOutput::Texture});
    const auto scene = renderer.outputTexture();
    REQUIRE(scene != 0);
    renderer.beginSurfaceOverlay(120, 75);
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    pixels.resize(120 * 75);
    REQUIRE(renderer.endSurfaceOverlay(pixels));
    CHECK(pixels.back() == 0xff0000ffu);
    CHECK(renderer.outputTexture() == scene);
    CHECK_FALSE(renderer.readOutput(0, pixels));
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("The interface is drawn over the image in screen pixels, blended, and with textures", "[gpu][renderer][ui]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    // One pixel wide and two high, stored bottom to top: green on top, blue below.
    const rm::TextureData stripes{.width = 1, .height = 2, .pixels = {0, 0, 255, 255, 0, 255, 0, 255}, .srgb = false};
    const rm::Result<rm::TextureHandle> stripesTexture = context.renderer->createTexture(stripes);
    REQUIRE(stripesTexture.has_value());

    const std::vector<rm::UiQuad> quads{
        rm::UiQuad{.position = {8.0f, 4.0f}, .size = {16.0f, 8.0f}, .color = {1.0f, 0.0f, 0.0f, 1.0f}},
        rm::UiQuad{.position = {40.0f, 0.0f}, .size = {8.0f, 8.0f}, .color = {1.0f, 1.0f, 1.0f, 0.5f}},
        rm::UiQuad{.position = {0.0f, 16.0f}, .size = {8.0f, 8.0f}, .texture = *stripesTexture},
    };
    context.renderer->render(rm::FrameView{.width = 64,
                                           .height = 32,
                                           .clearColor = {0.0f, 0.0f, 0.0f, 1.0f},
                                           .output = rm::FrameOutput::Texture,
                                           .ui = quads});
    const auto texture = static_cast<GLuint>(context.renderer->outputTexture());
    REQUIRE(texture != 0);
    std::vector<uint8_t> image(std::size_t{64} * 32 * 4);
    glGetTextureImage(texture, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(image.size()), image.data());
    // Screen pixel (x, y) counts from the top left; the image is stored from the bottom.
    const auto pixel = [&image](std::size_t x, std::size_t y)
    {
        const std::size_t offset = ((31 - y) * 64 + x) * 4;
        return std::array<int, 3>{image[offset], image[offset + 1], image[offset + 2]};
    };
    CHECK(pixel(10, 6) == std::array<int, 3>{255, 0, 0});
    CHECK(pixel(10, 20) == std::array<int, 3>{0, 0, 0});
    CHECK(pixel(7, 6) == std::array<int, 3>{0, 0, 0});  // just left of the red box
    CHECK(pixel(24, 6) == std::array<int, 3>{0, 0, 0}); // and just right of it
    CHECK(pixel(10, 3) == std::array<int, 3>{0, 0, 0}); // above
    for (const int channel : pixel(44, 4))
    {
        CHECK(channel >= 126);
        CHECK(channel <= 129);
    }
    CHECK(pixel(3, 18) == std::array<int, 3>{0, 255, 0});
    CHECK(pixel(3, 22) == std::array<int, 3>{0, 0, 255});
    CHECK(context.renderer->stats().drawCalls == 2); // the two plain boxes are one batch, the stripes another
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Each frame target keeps its own output texture and statistics", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    CHECK(context.renderer->outputTexture(1) == 0);

    const auto renderTarget = [&context](uint32_t target, uint32_t width, uint32_t height, const glm::vec4& clear,
                                         std::optional<rm::GridSettings> grid)
    {
        context.renderer->render(rm::FrameView{.width = width,
                                               .height = height,
                                               .clearColor = clear,
                                               .grid = grid,
                                               .output = rm::FrameOutput::Texture,
                                               .target = target});
    };
    renderTarget(0, 64, 32, {1.0f, 1.0f, 1.0f, 1.0f}, std::nullopt);
    renderTarget(1, 32, 16, {0.0f, 0.0f, 0.0f, 1.0f}, rm::GridSettings{});
    const auto gameTexture = static_cast<GLuint>(context.renderer->outputTexture(1));
    REQUIRE(gameTexture != 0);
    CHECK(gameTexture != context.renderer->outputTexture(0));
    CHECK(context.renderer->stats(0).drawCalls == 0);
    CHECK(context.renderer->stats(1).drawCalls == 1);

    // Rendering the other target again leaves this one's texture and statistics alone.
    renderTarget(0, 64, 32, {1.0f, 1.0f, 1.0f, 1.0f}, std::nullopt);
    CHECK(context.renderer->outputTexture(1) == gameTexture);
    CHECK(context.renderer->stats(1).drawCalls == 1);
    GLint width = 0;
    glGetTextureLevelParameteriv(gameTexture, 0, GL_TEXTURE_WIDTH, &width);
    CHECK(width == 32);
    std::vector<uint8_t> white(std::size_t{64} * 32 * 4);
    glGetTextureImage(static_cast<GLuint>(context.renderer->outputTexture(0)), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                      static_cast<GLsizei>(white.size()), white.data());
    CHECK(allColorChannelsNear(white, 255));

    CHECK(context.renderer->outputTexture(7) == 0);
    CHECK(context.renderer->stats(7).drawCalls == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Imported textures are uploaded and registered under their asset GUID", "[gpu][assets]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path textures = project.path() / "Assets" / "Textures";
    std::filesystem::create_directories(textures);
    const std::array<uint8_t, 16> pixels{255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
    REQUIRE(stbi_write_png((textures / "crate.png").string().c_str(), 2, 2, 4, pixels.data(), 8) != 0);
    std::ofstream(textures / "broken.png") << "not a png";

    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 2);
    CHECK(database.importAll(importers, *context.renderer, resources) == 1);

    const rm::AssetRecord* crate = database.findByPath("Assets/Textures/crate.png");
    const rm::AssetRecord* broken = database.findByPath("Assets/Textures/broken.png");
    REQUIRE(crate != nullptr);
    REQUIRE(broken != nullptr);
    CHECK(resources.findTexture(crate->id).isValid());
    CHECK_FALSE(resources.findTexture(broken->id).isValid());
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().kind == rm::AssetProblemKind::ImportFailed);
    CHECK(database.problems().front().path == "Assets/Textures/broken.png");
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);

    // The texture works in a material.
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());
    CHECK(context.renderer->createMaterial({.shader = *shader, .baseColorTexture = resources.findTexture(crate->id)}));

    const rm::Guid id = crate->id;
    database.unload(resources);
    CHECK_FALSE(resources.findTexture(id).isValid());
    CHECK(database.assets().empty());
}

TEST_CASE("Imported fonts are registered under their asset GUID and forgotten with it", "[gpu][assets][font]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::test::TemporaryDirectory project;
    const std::vector<uint8_t> font = rm::test::makeSquareFont();
    writeFile(project.path() / "Assets" / "Fonts" / "broken.ttf", "not a font");
    writeFile(project.path() / "Assets" / "Fonts" / "square.ttf",
              std::string_view(reinterpret_cast<const char*>(font.data()), font.size()));

    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 2);
    CHECK(database.importAll(importers, *context.renderer, resources) == 1);

    const rm::AssetRecord* square = database.findByPath("Assets/Fonts/square.ttf");
    const rm::AssetRecord* broken = database.findByPath("Assets/Fonts/broken.ttf");
    REQUIRE(square != nullptr);
    REQUIRE(broken != nullptr);
    CHECK(square->type == rm::AssetType::Font);
    CHECK(square->meta.importer == "font");
    const rm::FontResource* registered = resources.findFont(square->id);
    REQUIRE(registered != nullptr);
    REQUIRE(registered->data != nullptr);
    CHECK(*registered->data == font);
    CHECK(resources.findFont(broken->id) == nullptr);
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().path == "Assets/Fonts/broken.ttf");

    const rm::Guid id = square->id;
    database.unload(resources);
    CHECK(resources.findFont(id) == nullptr);
}

TEST_CASE("A material file draws the image it names by GUID and follows it when it changes", "[gpu][assets]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path textures = project.path() / "Assets" / "Textures";
    std::filesystem::create_directories(textures);
    std::filesystem::create_directories(project.path() / "Assets" / "Materials");
    const std::array<uint8_t, 4> pixel{200, 100, 50, 255};
    REQUIRE(stbi_write_png((textures / "brick.png").string().c_str(), 1, 1, 4, pixel.data(), 4) != 0);

    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    const rm::Guid brick = database.findByPath("Assets/Textures/brick.png")->id;
    REQUIRE(rm::saveMaterial(project.path() / "Assets" / "Materials" / "Wall.rmmat",
                             rm::MaterialFile{.texture = brick, .doubleSided = true}));
    database.refresh(project.path(), importers);

    // Assets/Materials comes before Assets/Textures, but materials are imported last.
    CHECK(database.importAll(importers, *context.renderer, resources) == 2);
    const rm::Guid wall = database.findByPath("Assets/Materials/Wall.rmmat")->id;
    CHECK(resources.findMaterial(wall).isValid());
    const rm::MaterialDescription* description = database.findMaterialDescription(wall);
    REQUIRE(description != nullptr);
    CHECK(description->texture == brick);
    CHECK(description->doubleSided);

    // The image goes away: the material is imported again (and shows the missing texture).
    std::filesystem::remove(textures / "brick.png");
    std::filesystem::remove(rm::metaPathFor(textures / "brick.png"));
    const std::vector<rm::Guid> changed = database.update(importers, *context.renderer, resources);
    CHECK(std::ranges::contains(changed, brick));
    CHECK(std::ranges::contains(changed, wall));
    CHECK(resources.findMaterial(wall).isValid());
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Imported models register their parts under GUIDs that the .meta file keeps", "[gpu][assets]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path models = project.path() / "Assets" / "Models";
    std::filesystem::create_directories(models);
    std::ofstream(models / "tri.obj") << "mtllib tri.mtl\no Tri\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Red\nf 1 2 3\n";
    std::ofstream(models / "tri.mtl") << "newmtl Red\nKd 1 0 0\n";
    std::ofstream(models / "broken.obj") << "v 0 0 0\n";
    std::filesystem::create_directories(project.path() / "Assets" / "Audio");
    std::filesystem::copy_file(std::filesystem::path(RM_TEST_DATA_DIR) / "Audio" / "step.wav",
                               project.path() / "Assets" / "Audio" / "step.wav");

    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 3);
    CHECK(database.importAll(importers, *context.renderer, resources) == 2);

    // Sounds are registered with their file, and their format is kept.
    const rm::AssetRecord* step = database.findByPath("Assets/Audio/step.wav");
    REQUIRE(step != nullptr);
    REQUIRE(database.findAudio(step->id) != nullptr);
    CHECK(database.findAudio(step->id)->frameCount == 800);
    REQUIRE(resources.findSound(step->id) != nullptr);
    CHECK(resources.findSound(step->id)->file.filename() == "step.wav");

    const rm::AssetRecord* tri = database.findByPath("Assets/Models/tri.obj");
    REQUIRE(tri != nullptr);
    const rm::ModelDescription* model = database.findModel(tri->id);
    REQUIRE(model != nullptr);
    REQUIRE(model->nodes.size() == 1);
    const rm::ModelNode node = model->nodes.front();
    CHECK(node.name == "Tri");
    CHECK(resources.findMesh(node.mesh).isValid());
    REQUIRE(resources.findMeshGeometry(node.mesh) != nullptr);
    CHECK(resources.findMeshGeometry(node.mesh)->positions.size() == 3);
    CHECK(resources.findMaterial(node.material).isValid());
    CHECK(tri->meta.subAssets.at("mesh/Tri") == node.mesh);
    CHECK(tri->meta.subAssets.at("material/Red") == node.material);
    const rm::AssetRecord* broken = database.findByPath("Assets/Models/broken.obj");
    REQUIRE(broken != nullptr);
    CHECK(database.findModel(broken->id) == nullptr);
    CHECK(database.problems().size() == 1);

    const rm::Result<rm::AssetMeta> saved = rm::loadAssetMeta(models / "tri.obj.meta");
    REQUIRE(saved);
    CHECK(saved->subAssets.size() == 2);
    CHECK(saved->subAssets.at("mesh/Tri") == node.mesh);

    // A scene referencing a model part needs its parent, but neither the sound nor the broken OBJ.
    rm::AssetDatabase runtime;
    rm::ResourceRegistry resident;
    runtime.refresh(project.path(), importers, rm::AssetMetadataAccess::Runtime);
    const auto source = "\"" + node.mesh.toString() + "\"";
    const auto loaded = runtime.importSceneAssets(source, importers, *context.renderer, resident);
    REQUIRE(loaded);
    REQUIRE(loaded->size() == 1);
    CHECK(loaded->front() == tri->id);
    CHECK(resident.findMesh(node.mesh).isValid());
    CHECK(resident.findSound(step->id) == nullptr);
    CHECK(runtime.problems().empty());
    const auto repeated = runtime.importSceneAssets(source, importers, *context.renderer, resident);
    REQUIRE(repeated);
    CHECK(repeated->empty());
    runtime.unload(resident);

    // Reopening the project gives the parts the same GUIDs.
    database.unload(resources);
    CHECK_FALSE(resources.findMesh(node.mesh).isValid());
    CHECK_FALSE(resources.findMaterial(node.material).isValid());
    CHECK(database.findAudio(step->id) == nullptr);
    CHECK(resources.findSound(step->id) == nullptr);
    database.refresh(project.path(), importers);
    CHECK(database.importAll(importers, *context.renderer, resources) == 2);
    const rm::AssetRecord* reopened = database.findByPath("Assets/Models/tri.obj");
    REQUIRE(reopened != nullptr);
    REQUIRE(database.findModel(reopened->id) != nullptr);
    CHECK(database.findModel(reopened->id)->nodes.front().mesh == node.mesh);
    CHECK(resources.findMesh(node.mesh).isValid());
}

TEST_CASE("Texture previews show the stored bytes and model thumbnails render into their own target", "[gpu][assets]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    // An sRGB texture's preview is read without decoding, so it shows the bytes as stored.
    const std::vector<uint8_t> pixels{200, 50, 25, 255, 200, 50, 25, 255, 200, 50, 25, 255, 200, 50, 25, 255};
    const auto colour = context.renderer->createTexture(rm::TextureData{.width = 2, .height = 2, .pixels = pixels});
    REQUIRE(colour.has_value());
    const auto preview = static_cast<GLuint>(context.renderer->previewTexture(*colour));
    REQUIRE(preview != 0);
    std::vector<uint8_t> read(pixels.size());
    glGetTextureImage(preview, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(read.size()), read.data());
    CHECK(read == pixels);
    const auto data =
        context.renderer->createTexture(rm::TextureData{.width = 2, .height = 2, .pixels = pixels, .srgb = false});
    REQUIRE(data.has_value());
    CHECK(context.renderer->previewTexture(*data) != 0);
    CHECK(context.renderer->previewTexture(rm::TextureHandle{}) == 0);

    const rm::test::TemporaryDirectory project;
    const std::filesystem::path models = project.path() / "Assets" / "Models";
    std::filesystem::create_directories(models);
    std::ofstream(models / "tri.obj") << "o Tri\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.importAll(importers, *context.renderer, resources) == 1);
    const rm::Guid tri = database.assets().front().id;

    rm::editor::ThumbnailCache thumbnails;
    CHECK(thumbnails.modelThumbnail(tri, *context.renderer) == 0);
    thumbnails.renderNext(*context.renderer, database, resources);
    const auto thumbnail = static_cast<GLuint>(thumbnails.modelThumbnail(tri, *context.renderer));
    REQUIRE(thumbnail != 0);
    CHECK(thumbnail == context.renderer->outputTexture(rm::editor::ThumbnailCache::kFirstTarget));
    GLint width = 0;
    glGetTextureLevelParameteriv(thumbnail, 0, GL_TEXTURE_WIDTH, &width);
    CHECK(width == static_cast<GLint>(rm::editor::ThumbnailCache::kSize));

    // The background fills the corners; the triangle, seen at an angle, covers some of the rest.
    constexpr std::size_t kSize = rm::editor::ThumbnailCache::kSize;
    std::vector<uint8_t> image(kSize * kSize * 4);
    glGetTextureImage(thumbnail, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(image.size()), image.data());
    const auto pixelAt = [&](std::size_t index) { return std::span(image).subspan(index * 4, 3); };
    CHECK(std::ranges::equal(pixelAt(0), pixelAt(kSize * kSize - 1)));
    std::size_t covered = 0;
    for (std::size_t index = 0; index < kSize * kSize; ++index)
    {
        covered += std::ranges::equal(pixelAt(index), pixelAt(0)) ? 0 : 1;
    }
    CHECK(covered > kSize * kSize / 20);

    // Unknown models and models with nothing drawn keep the placeholder.
    const rm::Guid unknown = rm::Guid::generate();
    CHECK(thumbnails.modelThumbnail(unknown, *context.renderer) == 0);
    thumbnails.renderNext(*context.renderer, database, resources);
    CHECK(thumbnails.modelThumbnail(unknown, *context.renderer) == 0);

    // Invalidated thumbnails are rendered again into the same target and keep the old image until then.
    thumbnails.invalidate(tri);
    CHECK(thumbnails.modelThumbnail(tri, *context.renderer) == thumbnail);
    thumbnails.renderNext(*context.renderer, database, resources);
    CHECK(thumbnails.modelThumbnail(tri, *context.renderer) == thumbnail);

    thumbnails.clear();
    CHECK(thumbnails.modelThumbnail(tri, *context.renderer) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Changed, new and removed assets are imported again behind the same GUIDs and handles", "[gpu][assets]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path models = project.path() / "Assets" / "Models";
    writeFile(models / "tri.obj", "mtllib tri.mtl\no Tri\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Red\nf 1 2 3\n");
    writeFile(models / "tri.mtl", "newmtl Red\nKd 1 0 0\nmap_Kd paint.png\n");
    writeFile(models / "notes.txt", "not an asset");
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());
    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.importAll(importers, *context.renderer, resources) == 1);
    const rm::Guid tri = database.assets().front().id;
    const rm::Guid mesh = database.findModel(tri)->nodes.front().mesh;
    const rm::MeshHandle meshHandle = resources.findMesh(mesh);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1); // paint.png is missing

    // The material library and the missing texture are watched.
    const std::vector<rm::AssetDependency> uses = database.dependencies(tri);
    REQUIRE(uses.size() == 2);
    CHECK(uses[0].path == "Assets/Models/tri.mtl");
    CHECK(uses[0].found);
    CHECK(uses[1].path == "Assets/Models/paint.png");
    CHECK_FALSE(uses[1].found);
    CHECK(database.update(importers, *context.renderer, resources).empty());

    // A changed source is imported again: the mesh keeps its GUID and handle with the new triangles, new parts are
    // registered and saved to the .meta file.
    editFile(models / "tri.obj",
             "mtllib tri.mtl\no Tri\nv 0 0 0\nv 2 0 0\nv 0 2 0\nusemtl Red\nf 1 2 3\no Quad\nv 0 0 1\nv 1 0 1\n"
             "v 1 1 1\nv 0 1 1\nf 4 5 6 7\n");
    CHECK(database.update(importers, *context.renderer, resources) == std::vector{tri});
    CHECK(resources.findMesh(mesh) == meshHandle);
    REQUIRE(resources.findMeshGeometry(mesh) != nullptr);
    CHECK(resources.findMeshGeometry(mesh)->boundsMax.x == 2.0f);
    const rm::AssetRecord* record = database.find(tri);
    REQUIRE(record != nullptr);
    const rm::Guid quad = record->meta.subAssets.at("mesh/Quad");
    CHECK(resources.findMesh(quad).isValid());
    CHECK(database.findModel(tri)->nodes.size() == 2);
    REQUIRE(rm::loadAssetMeta(models / "tri.obj.meta").has_value());
    CHECK(rm::loadAssetMeta(models / "tri.obj.meta")->subAssets.contains("mesh/Quad"));
    CHECK(database.update(importers, *context.renderer, resources).empty());

    // A dependency that appears causes an import too.
    const std::vector<uint8_t> pixels(4, 200);
    REQUIRE(stbi_write_png((models / "paint.png").string().c_str(), 1, 1, 4, pixels.data(), 4) != 0);
    // paint.png is an asset of its own as well, found before tri.obj.
    const std::vector<rm::Guid> appeared = database.update(importers, *context.renderer, resources);
    const rm::AssetRecord* paint = database.findByPath("Assets/Models/paint.png");
    REQUIRE(paint != nullptr);
    CHECK(appeared == std::vector{paint->id, tri});
    CHECK(database.dependencies(tri)[1].found);
    const rm::Guid paintTexture = database.find(tri)->meta.subAssets.at("texture/paint.png");
    CHECK(resources.findTexture(paintTexture).isValid());

    // A part the source no longer has is unregistered.
    editFile(models / "tri.obj", "mtllib tri.mtl\no Tri\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Red\nf 1 2 3\n");
    CHECK(database.update(importers, *context.renderer, resources) == std::vector{tri});
    CHECK_FALSE(resources.findMesh(quad).isValid());
    CHECK(resources.findMesh(mesh) == meshHandle);

    // A broken source keeps the previous version. It is not tried again, or reported again, until something it may
    // need changes.
    editFile(models / "tri.obj", "v 0 0 0\nf 1 2 3\n");
    CHECK(database.update(importers, *context.renderer, resources).empty());
    CHECK(resources.findMesh(mesh) == meshHandle);
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().kind == rm::AssetProblemKind::ImportFailed);
    CHECK(database.problems().front().message.ends_with("its previous import stays in use"));
    const std::size_t warnings = capture.countAtLeast(rm::LogLevel::Warn);
    CHECK(database.update(importers, *context.renderer, resources).empty());
    editFile(models / "notes.txt", "edited");
    CHECK(database.update(importers, *context.renderer, resources).empty());
    CHECK(database.problems().size() == 1);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == warnings);

    // Changed settings in the .meta file cause an import.
    editFile(models / "tri.obj", "mtllib tri.mtl\no Tri\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Red\nf 1 2 3\n");
    CHECK(database.update(importers, *context.renderer, resources) == std::vector{tri});
    CHECK(database.problems().empty());
    rm::AssetMeta meta = database.find(tri)->meta;
    meta.settings["scale"] = 3.0;
    REQUIRE(rm::saveAssetMeta(models / "tri.obj.meta", meta).has_value());
    CHECK(database.update(importers, *context.renderer, resources) == std::vector{tri});
    CHECK(resources.findMeshGeometry(mesh)->boundsMax.x == 3.0f);

    // A model that fails for want of a file is imported once the file is added.
    writeFile(models / "late.gltf",
              R"({"asset": {"version": "2.0"}, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
                  "meshes": [{"primitives": [{"attributes": {"POSITION": 0}}]}],
                  "buffers": [{"uri": "late.bin", "byteLength": 36}],
                  "bufferViews": [{"buffer": 0, "byteLength": 36}],
                  "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3",
                                 "min": [0, 0, 0], "max": [1, 1, 0]}]})");
    CHECK(database.update(importers, *context.renderer, resources).empty());
    const rm::AssetRecord* late = database.findByPath("Assets/Models/late.gltf");
    REQUIRE(late != nullptr);
    const rm::Guid lateId = late->id;
    CHECK(database.findModel(lateId) == nullptr);
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().path == "Assets/Models/late.gltf");
    const std::array<float, 9> positions{0, 0, 0, 1, 0, 0, 0, 1, 0};
    writeFile(models / "late.bin", std::string_view(reinterpret_cast<const char*>(positions.data()), 36));
    CHECK(database.update(importers, *context.renderer, resources) == std::vector{lateId});
    REQUIRE(database.findModel(lateId) != nullptr);
    CHECK(database.problems().empty());

    // A removed source unregisters everything it registered; its .meta file is reported.
    std::filesystem::remove(models / "tri.obj");
    const std::vector<rm::Guid> removed = database.update(importers, *context.renderer, resources);
    CHECK(removed == std::vector{tri});
    CHECK_FALSE(resources.findMesh(mesh).isValid());
    CHECK_FALSE(resources.findTexture(paintTexture).isValid());
    CHECK(database.findModel(tri) == nullptr);
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().kind == rm::AssetProblemKind::MissingSource);
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Renderer draws with fog and depth precision in every view", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto floor = context.renderer->createMesh(rm::primitives::plane(20.0f, 4));
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(floor.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*cube, material, glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})},
                           rm::DrawItem{*floor, material, glm::mat4(1.0f)}};

    for (const std::optional<rm::FogSettings> fog :
         {std::optional<rm::FogSettings>{}, std::optional<rm::FogSettings>{rm::FogSettings{.skyAmount = 0.0f}},
          std::optional<rm::FogSettings>{rm::FogSettings{.start = 0.0f, .end = 3.0f}}})
    {
        for (const float depthPrecision : {0.0f, 0.05f, 1.0f})
        {
            for (const rm::DebugView view : {rm::DebugView::None, rm::DebugView::Wireframe, rm::DebugView::Depth})
            {
                renderFrame(context, draws,
                            {.grid = rm::GridSettings{},
                             .sky = rm::SkySettings{},
                             .settings = {.internalHeight = 120,
                                          .depthPrecision = depthPrecision,
                                          .fog = fog,
                                          .shadows = rm::ShadowSettings{},
                                          .debugView = view}});
            }
        }
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Fog turns distant surfaces and the sky into the fog colour", "[gpu][renderer]")
{
    GpuContext context = createContext();
    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    constexpr int kFogValue = 200; // display-encoded
    const rm::FogSettings fog{
        .color = glm::convertSRGBToLinear(glm::vec3(kFogValue / 255.0f)), .start = 0.0f, .end = 0.001f};

    // A large cube around the camera: every pixel is a surface well past the fog's end.
    const std::array draws{rm::DrawItem{*cube,
                                        makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None}),
                                        glm::scale(glm::mat4(1.0f), glm::vec3(30.0f))}};
    rm::FrameView frame{.width = 320, .height = 240, .draws = draws, .settings = {.fog = fog}};
    frame.camera.position = {0.0f, 1.0f, 0.0f};
    CHECK(allColorChannelsNear(renderAndRead(context, frame), kFogValue));

    // No objects: the sky is fully covered with skyAmount 1, and untouched with 0.
    frame.draws = {};
    frame.sky = rm::SkySettings{};
    CHECK(allColorChannelsNear(renderAndRead(context, frame), kFogValue));
    frame.settings.fog->skyAmount = 0.0f;
    CHECK_FALSE(allColorChannelsNear(renderAndRead(context, frame), kFogValue));
}

TEST_CASE("Depth precision lets a farther surface win within one step", "[gpu][renderer]")
{
    GpuContext context = createContext();
    const auto plane = context.renderer->createMesh(rm::primitives::plane(4.0f));
    REQUIRE(plane.has_value());
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());
    // Drawn in material order: the farther, tilted plane first, then the nearer one facing the camera.
    const rm::MaterialHandle farMaterial = makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None});
    const rm::MaterialHandle nearMaterial = makeMaterial(context, {.shader = *shader, .cullMode = rm::CullMode::None});
    const glm::mat4 facingCamera = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), {1.0f, 0.0f, 0.0f});
    const std::array draws{
        rm::DrawItem{*plane, farMaterial,
                     glm::translate(glm::mat4(1.0f), {0.0f, 0.0f, 0.1f}) *
                         glm::rotate(glm::mat4(1.0f), glm::radians(30.0f), {0.0f, 1.0f, 0.0f}) * facingCamera},
        rm::DrawItem{*plane, nearMaterial, glm::translate(glm::mat4(1.0f), {0.0f, 0.0f, 0.4f}) * facingCamera}};

    // The normals view shows which plane is in front: red is 0.5 (linear) facing the camera, 0.75 tilted.
    rm::FrameView frame{.width = 320, .height = 240, .draws = draws, .settings = {.debugView = rm::DebugView::Normals}};
    frame.camera.position = {0.0f, 0.0f, 5.0f};
    const auto centreRed = [&context, &frame]
    {
        const std::vector<uint8_t> pixels = renderAndRead(context, frame);
        return static_cast<int>(pixels[(std::size_t{120} * 320 + 160) * 4]);
    };
    CHECK(centreRed() < 200); // the nearer plane, 4.6 m away
    // 4.6 m and 4.9 m both round to 5 m, so the plane drawn first keeps the pixel.
    frame.settings.depthPrecision = 1.0f;
    CHECK(centreRed() > 210);
    frame.settings.depthPrecision = 0.0f;
    CHECK(centreRed() < 200);
}

TEST_CASE("Renderer draws every render preset in every view", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Lit/Standard");
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto floor = context.renderer->createMesh(rm::primitives::plane(20.0f, 4));
    REQUIRE(shader.has_value());
    REQUIRE(cube.has_value());
    REQUIRE(floor.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
    const std::array draws{rm::DrawItem{*cube, material, glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})},
                           rm::DrawItem{*floor, material, glm::mat4(1.0f)}};
    const std::array<rm::Light, 1> lights{rm::Light{
        .type = rm::LightType::Spot, .position = {0.0f, 3.0f, 0.0f}, .intensity = 5.0f, .castsShadows = true}};

    for (rm::RenderSettings settings :
         std::array{rm::authenticPs1Preset(), rm::enhancedRetroPreset(), rm::modernLowPolyPreset()})
    {
        settings.fog = rm::FogSettings{};
        for (const rm::DebugView view :
             {rm::DebugView::None, rm::DebugView::Wireframe, rm::DebugView::Normals, rm::DebugView::Uvs,
              rm::DebugView::Depth, rm::DebugView::LightingOnly, rm::DebugView::Shadows})
        {
            settings.debugView = view;
            renderFrame(context, draws,
                        {.grid = rm::GridSettings{}, .sky = rm::SkySettings{}, .lights = lights, .settings = settings});
        }
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("The scene target is sized to the internal resolution", "[gpu][renderer]")
{
    GpuContext context = createContext();
    const rm::RendererStats& stats = context.renderer->stats();
    constexpr uint64_t kSceneBytesPerPixel = 8; // sRGB colour + float depth

    renderFrame(context, {});
    const uint64_t windowSized = stats.textureBytes;
    renderFrame(context, {}, {.settings = {.internalHeight = 120}});
    CHECK(windowSized - stats.textureBytes == (320 * 240 - 160 * 120) * kSceneBytesPerPixel);
    renderFrame(context, {}, {.settings = {.internalHeight = 120, .aspectRatio = 2.0f}});
    CHECK(windowSized - stats.textureBytes == (320 * 240 - 240 * 120) * kSceneBytesPerPixel);
    renderFrame(context, {});
    CHECK(stats.textureBytes == windowSized);
}

TEST_CASE("Missing grid, sky, shadow, debug and retro colour shaders disable those passes with one error each",
          "[gpu][renderer]")
{
    const rm::test::TemporaryDirectory emptyShaders;
    const rm::test::LogCapture capture;
    GpuContext context = createContext(emptyShaders.path());

    for (int frame = 0; frame < 3; ++frame)
    {
        renderFrame(context, {},
                    {.grid = rm::GridSettings{},
                     .sky = rm::SkySettings{},
                     .settings = {.colorBitsPerChannel = 5,
                                  .shadows = rm::ShadowSettings{},
                                  .debugView = rm::DebugView::Normals}});
    }
    CHECK(countErrors(capture, "Renderer") == 5);
    CHECK(countErrors(capture, "GL") == 0);
}

TEST_CASE("Renderer validates textures and materials", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());

    const auto empty = context.renderer->createTexture(rm::TextureData{});
    REQUIRE_FALSE(empty.has_value());
    CHECK(empty.error().code == rm::ErrorCode::InvalidArgument);

    const auto shortPixels = context.renderer->createTexture(
        rm::TextureData{.width = 4, .height = 4, .pixels = std::vector<uint8_t>(4 * 4 * 3)});
    REQUIRE_FALSE(shortPixels.has_value());
    CHECK(shortPixels.error().message.find("64 bytes") != std::string::npos);

    const auto huge = context.renderer->createTexture(rm::TextureData{.width = 1u << 20, .height = 1});
    REQUIRE_FALSE(huge.has_value());

    // Non-power-of-two sizes and linear (non-colour) data are supported.
    const auto odd = context.renderer->createTexture(
        rm::TextureData{.width = 3, .height = 5, .pixels = std::vector<uint8_t>(3 * 5 * 4, 9), .srgb = false});
    CHECK(odd.has_value());

    const auto noShader = context.renderer->createMaterial(rm::MaterialDesc{});
    REQUIRE_FALSE(noShader.has_value());
    CHECK(noShader.error().code == rm::ErrorCode::InvalidArgument);

    const auto badTexture =
        context.renderer->createMaterial(rm::MaterialDesc{.shader = *shader, .baseColorTexture = {42}});
    REQUIRE_FALSE(badTexture.has_value());
    CHECK(badTexture.error().code == rm::ErrorCode::InvalidArgument);

    CHECK(countErrors(capture, "GL") == 0);
}

TEST_CASE("Meshes, textures and materials update behind their handles and keep their contents on failure",
          "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const rm::RendererStats& stats = context.renderer->stats();
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());

    const auto texture = context.renderer->createTexture(
        rm::TextureData{.width = 2, .height = 2, .pixels = std::vector<uint8_t>(2 * 2 * 4, 10)});
    const auto mesh = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(texture.has_value());
    REQUIRE(mesh.has_value());
    const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader, .baseColorTexture = *texture});
    const std::array draws{rm::DrawItem{*mesh, material, glm::mat4(1.0f)}};
    renderFrame(context, draws);
    const uint64_t textureBytes = stats.textureBytes;
    const uint64_t bufferBytes = stats.bufferBytes;

    const std::vector<uint8_t> pixels(4 * 4 * 4, 77);
    REQUIRE(context.renderer->updateTexture(*texture, rm::TextureData{.width = 4, .height = 4, .pixels = pixels})
                .has_value());
    const auto preview = static_cast<GLuint>(context.renderer->previewTexture(*texture));
    std::vector<uint8_t> read(pixels.size());
    glGetTextureImage(preview, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(read.size()), read.data());
    CHECK(read == pixels);
    const rm::MeshData sphere = rm::primitives::sphere();
    REQUIRE(context.renderer->updateMesh(*mesh, sphere).has_value());
    REQUIRE(context.renderer->updateMaterial(material, {.shader = *shader, .baseColor = {1.0f, 0.0f, 0.0f, 1.0f}})
                .has_value());
    renderFrame(context, draws);
    CHECK(stats.triangles == sphere.indices.size() / 3);
    CHECK(stats.textureBytes > textureBytes);
    CHECK(stats.bufferBytes != bufferBytes);

    // Invalid data and unknown handles fail and change nothing.
    CHECK_FALSE(context.renderer->updateTexture(*texture, rm::TextureData{}).has_value());
    CHECK_FALSE(context.renderer->updateTexture(rm::TextureHandle{}, rm::TextureData{}).has_value());
    CHECK_FALSE(context.renderer->updateMesh(*mesh, rm::MeshData{}).has_value());
    CHECK_FALSE(context.renderer->updateMesh(rm::MeshHandle{99}, sphere).has_value());
    CHECK_FALSE(context.renderer->updateMaterial(material, {.shader = *shader, .baseColorTexture = {42}}).has_value());
    CHECK_FALSE(context.renderer->updateMaterial(rm::MaterialHandle{99}, {.shader = *shader}).has_value());
    renderFrame(context, draws);
    CHECK(stats.triangles == sphere.indices.size() / 3);
    glGetTextureImage(preview, 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(read.size()), read.data());
    CHECK(read == pixels);
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Loading the same shader twice returns the same handle", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const auto first = context.renderer->loadShader("Lit/Standard");
    const auto second = context.renderer->loadShader("Lit/Standard");
    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(*first == *second);
}

TEST_CASE("Shaders that fail to build fall back to the error shader", "[gpu][renderer]")
{
    const rm::test::TemporaryDirectory shaders;
    writeFile(shaders.path() / "Broken.vert", "#version 450 core\nvoid main() { this is not glsl }\n");
    writeFile(shaders.path() / "Broken.frag", "#version 450 core\nvoid main() {}\n");
    writeFile(shaders.path() / "MissingInclude.vert", "#version 450 core\n#include \"Nope.glsl\"\nvoid main() {}\n");
    writeFile(shaders.path() / "MissingInclude.frag", "#version 450 core\nvoid main() {}\n");

    const rm::test::LogCapture capture;
    GpuContext context = createContext(shaders.path());

    const auto broken = context.renderer->loadShader("Broken");
    const auto missingInclude = context.renderer->loadShader("MissingInclude");
    REQUIRE(broken.has_value());
    REQUIRE(missingInclude.has_value());
    CHECK(countErrors(capture, "Renderer") == 2);
    const bool namesFile = std::ranges::any_of(capture.messages, [](const rm::test::CapturedMessage& message)
                                               { return message.text.find("Nope.glsl") != std::string::npos; });
    CHECK(namesFile);

    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(cube.has_value());
    const std::array draws{rm::DrawItem{*cube, makeMaterial(context, {.shader = *broken}), glm::mat4(1.0f)},
                           rm::DrawItem{*cube, makeMaterial(context, {.shader = *missingInclude}), glm::mat4(1.0f)}};
    renderFrame(context, draws);
    CHECK(countErrors(capture, "GL") == 0);
}

TEST_CASE("Changed shaders reload behind the same handle and keep their last working version", "[gpu][renderer]")
{
    const rm::test::TemporaryDirectory shaders;
    writeFile(shaders.path() / "Tint.vert", kTintVertex);
    writeFile(shaders.path() / "Tint.frag", kTintFragment);
    writeFile(shaders.path() / "Parts/Tint.glsl", "vec4 tint() { return vec4(1.0, 0.0, 0.0, 1.0); }\n");

    const rm::test::LogCapture capture;
    GpuContext context = createContext(shaders.path());
    const auto shader = context.renderer->loadShader("Tint");
    REQUIRE(shader.has_value());
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    REQUIRE(cube.has_value());
    const std::array draws{rm::DrawItem{*cube, makeMaterial(context, {.shader = *shader}), glm::mat4(1.0f)}};
    renderFrame(context, draws);

    CHECK(context.renderer->reloadChangedShaders() == 0);

    editFile(shaders.path() / "Parts/Tint.glsl", "vec4 tint() { return vec4(0.0, 1.0, 0.0, 1.0); }\n");
    CHECK(context.renderer->reloadChangedShaders() == 1);
    CHECK(context.renderer->reloadChangedShaders() == 0);
    const auto again = context.renderer->loadShader("Tint");
    REQUIRE(again.has_value());
    CHECK(*again == *shader);
    renderFrame(context, draws);
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);

    editFile(shaders.path() / "Tint.frag", "#version 450 core\nvoid main() { this is not glsl }\n");
    CHECK(context.renderer->reloadChangedShaders() == 0);
    CHECK(countErrors(capture, "Renderer") == 1);
    const bool keepsPrevious =
        std::ranges::any_of(capture.messages, [](const rm::test::CapturedMessage& message)
                            { return message.text.find("keeps its previous version") != std::string::npos; });
    CHECK(keepsPrevious);
    renderFrame(context, draws);
    CHECK(context.renderer->reloadChangedShaders() == 0);
    CHECK(countErrors(capture, "Renderer") == 1);

    editFile(shaders.path() / "Tint.frag", kTintFragment);
    CHECK(context.renderer->reloadChangedShaders() == 1);
    renderFrame(context, draws);
    CHECK(countErrors(capture, "Renderer") == 1);
    CHECK(countErrors(capture, "GL") == 0);
}

TEST_CASE("A shader that failed to build is rebuilt once it is fixed", "[gpu][renderer]")
{
    const rm::test::TemporaryDirectory shaders;
    writeFile(shaders.path() / "Tint.vert", kTintVertex);
    writeFile(shaders.path() / "Tint.frag", kTintFragment);

    const rm::test::LogCapture capture;
    GpuContext context = createContext(shaders.path());
    const auto shader = context.renderer->loadShader("Tint");
    REQUIRE(shader.has_value());
    CHECK(countErrors(capture, "Renderer") == 1); // Parts/Tint.glsl does not exist yet.
    CHECK(context.renderer->reloadChangedShaders() == 0);

    writeFile(shaders.path() / "Parts/Tint.glsl", "vec4 tint() { return vec4(1.0); }\n");
    CHECK(context.renderer->reloadChangedShaders() == 1);
    CHECK(countErrors(capture, "Renderer") == 1);
}

TEST_CASE("A missing built-in shader loads once its files appear", "[gpu][renderer]")
{
    const rm::test::TemporaryDirectory shaders;
    std::filesystem::copy(RM_TEST_SHADER_DIR, shaders.path(), std::filesystem::copy_options::recursive);
    const std::filesystem::path grid = shaders.path() / "Environment";
    const rm::Result<std::string> gridVertex = rm::readTextFile(grid / "Grid.vert");
    const rm::Result<std::string> gridFragment = rm::readTextFile(grid / "Grid.frag");
    REQUIRE(gridVertex.has_value());
    REQUIRE(gridFragment.has_value());
    std::filesystem::remove(grid / "Grid.vert");
    std::filesystem::remove(grid / "Grid.frag");

    const rm::test::LogCapture capture;
    GpuContext context = createContext(shaders.path());
    renderFrame(context, {}, {.grid = rm::GridSettings{}});
    CHECK(context.renderer->stats().drawCalls == 0);
    CHECK(context.renderer->reloadChangedShaders() == 0);
    renderFrame(context, {}, {.grid = rm::GridSettings{}});
    CHECK(countErrors(capture, "Renderer") == 1);

    writeFile(grid / "Grid.vert", *gridVertex);
    writeFile(grid / "Grid.frag", *gridFragment);
    context.renderer->reloadChangedShaders();
    renderFrame(context, {}, {.grid = rm::GridSettings{}});
    CHECK(context.renderer->stats().drawCalls == 1);
    CHECK(countErrors(capture, "Renderer") == 1);
    CHECK(countErrors(capture, "GL") == 0);
}

TEST_CASE("Renderer reports missing shader files and invalid meshes as errors", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto missing = context.renderer->loadShader("DoesNotExist");
    REQUIRE_FALSE(missing.has_value());
    CHECK(missing.error().code == rm::ErrorCode::NotFound);

    rm::MeshData outOfRange = rm::primitives::cube();
    outOfRange.indices[5] = 99;
    const auto mesh = context.renderer->createMesh(outOfRange);
    REQUIRE_FALSE(mesh.has_value());
    CHECK(mesh.error().code == rm::ErrorCode::InvalidArgument);
}

TEST_CASE("The showcase scene renders through the scene renderer", "[gpu][scene]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());
    REQUIRE(rm::ShowcaseScene::registerResources(*context.renderer, resources).has_value());
    rm::Scene scene;
    rm::ShowcaseScene showcase;
    showcase.create(scene);
    showcase.update(scene, 1.0f);

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame{.width = 320, .height = 240, .settings = rm::modernLowPolyPreset()};
    CHECK(sceneRenderer.buildFrame(scene, resources, frame));
    CHECK(frame.draws.size() == 4);
    CHECK(frame.lights.size() == 2);
    frame.grid = rm::GridSettings{};
    for (int index = 0; index < 3; ++index)
    {
        rm::InputState input;
        context.platform->pollEvents(input);
        context.renderer->render(frame);
        context.window->swapBuffers();
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Only one Platform can exist at a time", "[gpu][platform]")
{
    auto first = rm::Platform::initialize();
    REQUIRE(first.has_value());
    const auto second = rm::Platform::initialize();
    CHECK_FALSE(second.has_value());
}

TEST_CASE("Shapes are generated, drawn, edited and released without growing GPU memory", "[gpu][scene][world]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());
    const rm::Guid grass(40, 1);
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());
    REQUIRE(resources.addMaterial(grass, makeMaterial(context, {.shader = *shader})).has_value());

    rm::Scene scene;
    rm::GameObject box = scene.createGameObject("Box");
    box.addComponent<rm::ShapeComponent>(rm::ShapeComponent{.size = {2.0f, 1.0f, 3.0f}});
    box.addComponent<rm::SurfaceMaterialsComponent>(rm::SurfaceMaterialsComponent{.top = grass});
    rm::GameObject twin = scene.createGameObject("Twin");
    twin.addComponent<rm::ShapeComponent>(rm::ShapeComponent{.size = {2.0f, 1.0f, 3.0f}});

    rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    const rm::geometry::TerrainLibrary terrains;
    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame{.width = 320, .height = 240, .settings = rm::modernLowPolyPreset()};
    geometry.update(scene, *context.renderer, resources, library, terrains);
    sceneRenderer.buildFrame(scene, resources, frame);
    // A box has top, side and bottom surfaces; identical shapes share their meshes.
    CHECK(frame.draws.size() == 6);
    CHECK(geometry.stats().shapes == 1);
    CHECK(geometry.stats().meshes == 3);
    CHECK(geometry.stats().slotsCreated == 3);
    CHECK(frame.draws[0].material == resources.findMaterial(grass));
    CHECK(frame.draws[0].mesh == frame.draws[3].mesh);
    CHECK(box.getComponent<rm::GeneratedMeshComponent>().parts.size() == 3);

    frame.grid = rm::GridSettings{};
    for (int index = 0; index < 2; ++index)
    {
        rm::InputState input;
        context.platform->pollEvents(input);
        context.renderer->render(frame);
        context.window->swapBuffers();
    }
    CHECK(context.renderer->stats().drawCalls >= 6);

    // Dragging a size handle makes a new shape every frame; the meshes of old sizes are recycled.
    const uint64_t bufferBytesBefore = context.renderer->stats().bufferBytes;
    for (int step = 0; step < 100; ++step)
    {
        box.getComponent<rm::ShapeComponent>().size.x = 2.0f + 0.05f * static_cast<float>(step);
        geometry.update(scene, *context.renderer, resources, library, terrains);
    }
    CHECK(geometry.stats().slotsCreated <= 3 * (rm::GeometrySystem::kReleaseDelay + 3));
    sceneRenderer.buildFrame(scene, resources, frame);
    CHECK(frame.draws.size() == 6);
    rm::InputState input;
    context.platform->pollEvents(input);
    context.renderer->render(frame);
    context.window->swapBuffers();
    CHECK(context.renderer->stats().bufferBytes < bufferBytesBefore + 64 * 1024);

    // A shape that becomes a different kind keeps drawing; deleting the shapes releases everything.
    box.getComponent<rm::ShapeComponent>().kind = rm::geometry::ShapeKind::Ramp;
    geometry.update(scene, *context.renderer, resources, library, terrains);
    CHECK(box.getComponent<rm::GeneratedMeshComponent>().parts.size() == 3);
    box.removeComponent<rm::ShapeComponent>();
    geometry.update(scene, *context.renderer, resources, library, terrains);
    CHECK_FALSE(box.hasComponent<rm::GeneratedMeshComponent>());
    scene.clear();
    for (uint64_t index = 0; index <= rm::GeometrySystem::kReleaseDelay; ++index)
    {
        geometry.update(scene, *context.renderer, resources, library, terrains);
    }
    const rm::GeometryStats stats = geometry.stats();
    CHECK(stats.shapes == 0);
    CHECK(stats.meshes == 0);
    CHECK(stats.pooledSlots == stats.slotsCreated);
    CHECK(countErrors(capture, "Geometry") == 0);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("Scenes that share a registry share the shape meshes of one geometry system", "[gpu][scene][world]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());

    // The editor's scene and the Shapes panel's preview scene, each with the default box.
    rm::Scene edited;
    edited.createGameObject("Box").addComponent<rm::ShapeComponent>();
    rm::Scene preview;
    preview.createGameObject("Box").addComponent<rm::ShapeComponent>();

    rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    const rm::geometry::TerrainLibrary terrains;
    rm::SceneRenderer sceneRenderer;
    geometry.update(preview, *context.renderer, resources, library, terrains);
    geometry.update(edited, *context.renderer, resources, library, terrains);
    for (rm::Scene* scene : {&edited, &preview})
    {
        rm::FrameView frame{.width = 320, .height = 240, .settings = rm::modernLowPolyPreset()};
        sceneRenderer.buildFrame(*scene, resources, frame);
        CHECK(frame.draws.size() == 3);
    }
    CHECK(geometry.stats().meshes == 3);
    CHECK(countErrors(capture, "Geometry") == 0);
}

TEST_CASE("A road that follows the ground lies on the shape below it and passes under a bridge", "[gpu][scene][world]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());

    rm::Scene scene;
    scene.createGameObject("Platform")
        .addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 1.0f, 8.0f}});
    rm::GameObject bridge = scene.createGameObject("Bridge");
    bridge.getTransform().position = {0.0f, 4.0f, 0.0f};
    bridge.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 2.0f}});
    rm::GameObject road = scene.createGameObject("Road");
    road.addComponent<rm::PathComponent>();
    for (const float x : {-3.0f, 3.0f})
    {
        rm::GameObject point = scene.createGameObject("Point");
        REQUIRE(point.setParent(road, false));
        point.getTransform().position = {x, 0.9f, 0.0f};
    }

    rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    const rm::geometry::TerrainLibrary terrains;
    geometry.update(scene, *context.renderer, resources, library, terrains);
    const auto* generated = road.tryGetComponent<rm::GeneratedMeshComponent>();
    REQUIRE(generated != nullptr);
    REQUIRE_FALSE(generated->parts.empty());
    float top = std::numeric_limits<float>::lowest();
    for (const rm::GeneratedPart& part : generated->parts)
    {
        const rm::MeshGeometry* mesh = resources.findMeshGeometry(part.mesh);
        REQUIRE(mesh != nullptr);
        top = std::max(top, mesh->boundsMax.y);
    }
    CHECK(top > 1.0f);
    CHECK(top < 1.2f);
    CHECK(countErrors(capture, "Geometry") == 0);
}

// Not run with the other tests (hidden by the leading dot). Run it with `RetroModernTests "[benchmark]"` to measure the
// large-scene budgets of the world-building plan; the numbers are printed, they are not checked.
TEST_CASE("A large world builds and draws within the budgets", "[.][benchmark][gpu][world]")
{
    GpuContext context = createContext();
    rm::ResourceRegistry resources;
    REQUIRE(rm::registerBuiltinResources(*context.renderer, resources).has_value());
    const rm::Guid grass(40, 1);
    const auto shader = context.renderer->loadShader("Lit/Standard");
    REQUIRE(shader.has_value());
    REQUIRE(resources.addMaterial(grass, makeMaterial(context, {.shader = *shader})).has_value());

    rm::Scene scene;
    for (int index = 0; index < 2000; ++index)
    {
        rm::GameObject box = scene.createGameObject("Box");
        const auto size = 1.0f + static_cast<float>(index % 20) * 0.25f;
        box.addComponent<rm::ShapeComponent>(rm::ShapeComponent{.size = {size, 1.0f, size}});
        box.addComponent<rm::SurfaceMaterialsComponent>(rm::SurfaceMaterialsComponent{.top = grass});
        box.getTransform().position = {static_cast<float>(index % 50) * 10.0f - 250.0f, 0.0f,
                                       static_cast<float>(index / 50) * 10.0f - 200.0f};
    }
    rm::geometry::TerrainLibrary terrains;
    const rm::Guid terrainId(41, 1);
    terrains.set(terrainId, rm::geometry::makeFlatHeightfield(rm::geometry::kMaxTerrainCells, 1.0f));
    rm::GameObject terrain = scene.createGameObject("Terrain");
    terrain.addComponent<rm::TerrainComponent>(rm::TerrainComponent{terrainId});
    terrain.addComponent<rm::SurfaceMaterialsComponent>(rm::SurfaceMaterialsComponent{.top = grass});
    terrain.getTransform().position = {-256.0f, -1.0f, -256.0f};
    for (int road = 0; road < 20; ++road)
    {
        rm::GameObject path = scene.createGameObject("Road");
        path.addComponent<rm::PathComponent>(rm::PathComponent{});
        path.addComponent<rm::SurfaceMaterialsComponent>(rm::SurfaceMaterialsComponent{.top = grass});
        path.getTransform().position = {-200.0f + static_cast<float>(road) * 20.0f, 0.0f, -200.0f};
        for (int point = 0; point < 10; ++point)
        {
            rm::GameObject child = scene.createGameObject("Point");
            child.setParent(path, false);
            child.getTransform().position = {static_cast<float>(point % 3) * 5.0f, 0.0f,
                                             static_cast<float>(point) * 40.0f};
        }
    }
    scene.updateWorldTransforms();

    using Clock = std::chrono::steady_clock;
    const auto millisecondsSince = [](Clock::time_point start)
    { return std::chrono::duration<double, std::milli>(Clock::now() - start).count(); };

    rm::GeometrySystem geometry;
    const rm::geometry::GeometryLibrary library;
    auto start = Clock::now();
    for (int update = 0; update < 20; ++update)
    {
        geometry.update(scene, *context.renderer, resources, library, terrains);
    }
    std::printf(
        "[benchmark] first 20 GeometrySystem updates (2000 shapes, 512 m terrain, 20 paths): %.1f ms, %zu meshes\n",
        millisecondsSince(start), static_cast<std::size_t>(geometry.stats().meshes));

    start = Clock::now();
    constexpr int kRepeats = 100;
    for (int update = 0; update < kRepeats; ++update)
    {
        geometry.update(scene, *context.renderer, resources, library, terrains);
    }
    std::printf("[benchmark] unchanged GeometrySystem update: %.3f ms (budget 0.5 ms for 2000 shapes)\n",
                millisecondsSince(start) / kRepeats);

    // The same without the terrain and the paths, to see what the shapes alone cost.
    {
        std::vector<rm::GameObject> others{terrain};
        for (const rm::Guid& id : scene.rootObjects())
        {
            if (rm::GameObject object = scene.findByGuid(id); object.hasComponent<rm::PathComponent>())
            {
                others.push_back(object);
            }
        }
        for (rm::GameObject& object : others)
        {
            object.destroy();
        }
        for (uint64_t index = 0; index <= rm::GeometrySystem::kReleaseDelay; ++index)
        {
            geometry.update(scene, *context.renderer, resources, library, terrains);
        }
        start = Clock::now();
        for (int update = 0; update < kRepeats; ++update)
        {
            geometry.update(scene, *context.renderer, resources, library, terrains);
        }
        std::printf("[benchmark] unchanged update with the 2000 shapes alone: %.3f ms\n",
                    millisecondsSince(start) / kRepeats);
    }

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame{.width = 1920, .height = 1080, .settings = rm::modernLowPolyPreset()};
    frame.camera.position = {0.0f, 40.0f, 120.0f};
    frame.camera.lookAt({0.0f, 0.0f, 0.0f});
    double total = 0.0;
    for (int index = 0; index < 30; ++index)
    {
        start = Clock::now();
        sceneRenderer.buildFrame(scene, resources, frame);
        rm::InputState input;
        context.platform->pollEvents(input);
        context.renderer->render(frame);
        context.window->swapBuffers();
        if (index >= 10)
        {
            total += millisecondsSince(start);
        }
    }
    const rm::RendererStats& stats = context.renderer->stats();
    std::printf("[benchmark] frame build + render at 1080p: %.2f ms per frame; %u draws, %u culled, %llu triangles, "
                "GPU %.2f ms\n",
                total / 20.0, stats.drawCalls, stats.culledDraws, static_cast<unsigned long long>(stats.triangles),
                stats.gpuMilliseconds);
    SUCCEED();
}
