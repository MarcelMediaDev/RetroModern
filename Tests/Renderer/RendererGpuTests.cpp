// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Renderer/RendererGpuTests.cpp
//  Description: GPU tests ([gpu]): create a hidden window with an OpenGL 4.5 debug context, start the renderer,
//               load shaders (including the error-shader fallback), upload primitive meshes and render frames
//               without any driver errors.
// =====================================================================================================================

#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Renderer/Renderer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <fstream>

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

void renderFrame(GpuContext& context, std::span<const rm::DrawItem> draws)
{
    rm::InputState input;
    context.platform->pollEvents(input);
    rm::FrameView frame{.width = 320, .height = 240, .clearColor = {0.1f, 0.1f, 0.1f, 1.0f}, .draws = draws};
    frame.camera.position = {0.0f, 2.0f, 5.0f};
    frame.camera.lookAt({0.0f, 0.0f, 0.0f});
    context.renderer->render(frame);
    context.window->swapBuffers();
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

    const auto shader = context.renderer->loadShader("Debug/NormalShaded");
    REQUIRE(shader.has_value());
    const auto cube = context.renderer->createMesh(rm::primitives::cube());
    const auto sphere = context.renderer->createMesh(rm::primitives::sphere());
    const auto cylinder = context.renderer->createMesh(rm::primitives::cylinder());
    const auto plane = context.renderer->createMesh(rm::primitives::plane(10.0f, 4));
    REQUIRE(cube.has_value());
    REQUIRE(sphere.has_value());
    REQUIRE(cylinder.has_value());
    REQUIRE(plane.has_value());

    // More draws than the initial object-uniform capacity, to exercise buffer growth.
    std::vector<rm::DrawItem> draws;
    for (int index = 0; index < 100; ++index)
    {
        const std::array meshes{*cube, *sphere, *cylinder};
        const glm::vec3 offset{static_cast<float>(index % 10) - 5.0f, 0.5f, -static_cast<float>(index / 10)};
        draws.push_back({meshes[static_cast<std::size_t>(index) % meshes.size()], *shader,
                         glm::translate(glm::mat4(1.0f), offset)});
    }
    draws.push_back({*plane, *shader, glm::mat4(1.0f)});

    renderFrame(context, draws);
    renderFrame(context, draws);
    renderFrame(context, {});

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Loading the same shader twice returns the same handle", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const auto first = context.renderer->loadShader("Debug/NormalShaded");
    const auto second = context.renderer->loadShader("Debug/NormalShaded");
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
    const std::array draws{rm::DrawItem{*cube, *broken, glm::mat4(1.0f)},
                           rm::DrawItem{*cube, *missingInclude, glm::mat4(1.0f)}};
    renderFrame(context, draws);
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

TEST_CASE("Only one Platform can exist at a time", "[gpu][platform]")
{
    auto first = rm::Platform::initialize();
    REQUIRE(first.has_value());
    const auto second = rm::Platform::initialize();
    CHECK_FALSE(second.has_value());
}
