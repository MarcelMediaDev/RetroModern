// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Renderer/RendererGpuTests.cpp
//  Description: GPU tests ([gpu]): create a hidden window with an OpenGL 4.5 debug context, start the renderer,
//               load the test shader, upload a mesh and draw a frame without any driver errors.
// =====================================================================================================================

#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Renderer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

namespace
{

struct GpuContext
{
    std::unique_ptr<rm::Platform> platform;
    std::unique_ptr<rm::Window> window;
    std::unique_ptr<rm::Renderer> renderer;
};

GpuContext createContext()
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
        .shaderDirectory = RM_TEST_SHADER_DIR,
        .enableDebugOutput = true,
    });
    REQUIRE(renderer.has_value());
    context.renderer = std::move(*renderer);
    return context;
}

const rm::MeshData kTriangle{
    .vertices = {{{-0.5f, -0.5f, 0.5f}, {1, 0, 0, 1}},
                 {{0.5f, -0.5f, 0.5f}, {0, 1, 0, 1}},
                 {{0, 0.5f, 0.5f}, {0, 0, 1, 1}}},
    .indices = {0, 1, 2},
};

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

TEST_CASE("Renderer draws the test triangle without GL errors", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto shader = context.renderer->loadShader("Debug/VertexColor");
    REQUIRE(shader.has_value());
    const auto mesh = context.renderer->createMesh(kTriangle);
    REQUIRE(mesh.has_value());

    rm::InputState input;
    context.platform->pollEvents(input);
    context.renderer->beginFrame(rm::FrameDesc{320, 240, {0.1f, 0.1f, 0.1f, 1.0f}});
    context.renderer->draw(*mesh, *shader);
    context.window->swapBuffers();

    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 0);
}

TEST_CASE("Loading the same shader twice returns the same handle", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();
    const auto first = context.renderer->loadShader("Debug/VertexColor");
    const auto second = context.renderer->loadShader("Debug/VertexColor");
    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(*first == *second);
}

TEST_CASE("Renderer reports missing shaders and invalid meshes as errors", "[gpu][renderer]")
{
    const rm::test::LogCapture capture;
    GpuContext context = createContext();

    const auto missing = context.renderer->loadShader("DoesNotExist");
    REQUIRE_FALSE(missing.has_value());
    CHECK(missing.error().code == rm::ErrorCode::NotFound);

    rm::MeshData outOfRange = kTriangle;
    outOfRange.indices = {0, 1, 7};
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
