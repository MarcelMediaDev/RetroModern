// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Tests/Unit/RuntimeProfileTests.cpp
//  Description: Checks bounded runtime captures, frame reports and project preset precedence.
// =====================================================================================================================

#include "Editor/Application/EditorContext.h"
#include "Engine/Core/FileSystem.h"
#include "Runtime/Application/RuntimeMonitor.h"
#include "Runtime/Application/RuntimeProfile.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

TEST_CASE("Runtime profiles respect capacity and report the worst scene and frame", "[runtime][profile]")
{
    rm::test::TemporaryDirectory directory;
    const auto base = directory.path() / "Logs" / "profile";
    rm::RuntimeProfile profile(2);
    CHECK_FALSE(profile.write(base, {}));
    rm::FrameView frame;
    rm::RendererStats stats{.internalWidth = 427, .internalHeight = 240};
    profile.record(frame, stats, {}, "Title", 10, 1, 1);
    frame.settings.elapsedSeconds = 3;
    profile.record(frame, stats, {.scripts = 12}, "Foregate", 40, 15, 2);
    CHECK(profile.full());
    profile.record(frame, stats, {}, "Unexpected", 100, 0, 0);
    CHECK(profile.size() == 2);
    REQUIRE(profile.write(base, {.device = "Test GPU"}));
    const auto csv = rm::readTextFile(base.parent_path() / "profile.csv");
    const auto report = rm::readTextFile(base.parent_path() / "profile.txt");
    REQUIRE(csv);
    REQUIRE(report);
    CHECK(std::ranges::count(*csv, '\n') == 3);
    CHECK(csv->contains("2,1,3.0000,40.0000,0,12.0000"));
    CHECK(csv->contains(",427,240,0,0"));
    CHECK(report->contains("#2 Foregate @ 3.000s"));
    CHECK(report->contains("Overall | 2 frames | 40.0 FPS"));
    CHECK(report->contains("p99 40.00"));
    CHECK_FALSE(report->contains("Unexpected"));
}

TEST_CASE("Scene View inspection follows the primary camera and clears stale visibility", "[editor][renderer]")
{
    rm::editor::EditorContext context;
    context.gameAspectRatio = 427.0f / 240.0f;
    rm::FrameView frame;
    frame.camera.position = {11, 4, 7};
    const auto game = frame.camera;
    context.gameCullingToggle() = true;
    context.prepareSceneView(frame, true);
    REQUIRE(frame.cullingViewProjection);
    CHECK(*frame.cullingViewProjection == game.projectionMatrix(context.gameAspectRatio) * game.viewMatrix());
    CHECK(frame.camera.position == context.camera.camera().position);
    context.prepareSceneView(frame, false);
    CHECK_FALSE(context.inspectedCamera);
    CHECK_FALSE(frame.cullingViewProjection);
    context.gameCullingToggle() = false;
    context.prepareSceneView(frame, true);
    CHECK_FALSE(frame.cullingViewProjection);
}

TEST_CASE("Game View inherits a project preset until a scene overrides it", "[editor][project]")
{
    rm::editor::EditorContext context;
    context.renderSettings = rm::modernLowPolyPreset();
    CHECK(context.gameRenderSettings().internalHeight == 0);
    context.projectRenderPreset = "PS1 Widescreen";
    CHECK(context.gameRenderSettings().internalHeight == 360);
    CHECK(context.gameRenderSettings().affineTextureMapping == 0);
    context.scene.environment().renderPreset = "Modern Low-Poly";
    CHECK(context.gameRenderSettings().internalHeight == 0);
}

TEST_CASE("Live monitor isolates the current scene and holds a load hitch without pausing play", "[runtime][monitor]")
{
    rm::RuntimeMonitor monitor;
    rm::FrameView frame;
    rm::RendererStats stats;
    monitor.present(frame, stats, {}, "Hidden", 200, 0, 0);
    CHECK(monitor.peak().ms == 0);
    monitor.toggle();
    monitor.present(frame, stats, {.load = 52, .files = 3, .imports = 40, .imported = 8}, "JohnGregoryCourt", 55, 1, 1);
    CHECK(monitor.peak().hottest() == rm::RuntimeMonitor::Imports);
    CHECK(monitor.peak().imported == 8);
    CHECK(monitor.peak().cost[rm::RuntimeMonitor::Setup] == 9);
    monitor.present(frame, stats, {.scripts = 7}, "Flat", 10, 2, 1);
    monitor.freeze();
    REQUIRE(monitor.frozen());
    monitor.present(frame, stats, {}, "Hidden", 300, 0, 0);
    CHECK(monitor.average().ms == 10);
    CHECK(monitor.average().hottest() == rm::RuntimeMonitor::Scripts);
    CHECK(std::string_view(monitor.peak().scene.data()) == "JohnGregoryCourt");
    monitor.freeze(true);
    CHECK(monitor.displayed().ms == 55);
    monitor.freeze();
    CHECK_FALSE(monitor.frozen());
    for (int i = 0; i < 700; ++i)
        monitor.present(frame, stats, {}, "Flat", 10, 1, 1);
    CHECK(monitor.peak().ms == 10);
    monitor.toggle();
    CHECK_FALSE(monitor.visible());
    CHECK(monitor.peak().ms == 0);
}

TEST_CASE("Delayed GPU time belongs to the submitted frame across a cut", "[runtime][monitor]")
{
    rm::RuntimeMonitor monitor;
    rm::FrameView frame;
    rm::RendererStats stats;
    monitor.toggle();
    monitor.present(frame, stats, {}, "Exterior", 50, 41, 1);
    stats.gpuSampleLag = 1;
    stats.gpuMilliseconds = 39;
    stats.passGpuMilliseconds[1] = 35;
    monitor.present(frame, stats, {}, "Interior", 9, 1, 1);
    CHECK(monitor.peak().gpuReady);
    CHECK(monitor.peak().hottest() == rm::RuntimeMonitor::Opaque);
    CHECK_FALSE(monitor.average().gpuReady);
    stats.gpuSampleLag = 0;
    monitor.present(frame, stats, {}, "Interior", 8, 1, 1);
    monitor.freeze();
    CHECK_FALSE(monitor.average().gpuReady);
    monitor.freeze();
    stats.gpuSampleLag = 1;
    monitor.present(frame, stats, {}, "Interior", 10, 1, 1);
    monitor.freeze();
    CHECK_FALSE(monitor.average().gpuReady);
}

TEST_CASE("Render detail explains the live Render row without adding culling or nested draws twice", "[runtime][monitor]")
{
    using Monitor = rm::RuntimeMonitor;
    Monitor monitor;
    rm::FrameView frame;
    rm::RendererStats stats;
    monitor.toggleRenderDetail();
    REQUIRE(monitor.visible());
    stats.cpuMilliseconds = 13;
    stats.prepareMilliseconds = 3;
    stats.shadowMilliseconds = 1;
    stats.sceneMilliseconds = 6;
    stats.finishMilliseconds = 2;
    stats.cpuDetail = {.opaqueMs = 5, .skyMs = 0.5f, .transparentMs = 0.5f,
                       .postMs = 1, .upscaleMs = 0.5f, .uiMs = 0.5f, .measuredDraws = true,
                       .materialMs = 1, .objectMs = 1, .submitMs = 3, .meshDraws = 80};
    monitor.present(frame, stats, {}, "Title", 18, 3, 2);
    CHECK(monitor.displayed().renderRow() == 10);
    CHECK(monitor.displayed().stages[Monitor::FrameSetup] == 1);
    stats.cpuMilliseconds = 11;
    stats.sceneMilliseconds = 4;
    stats.cpuDetail.opaqueMs = 3;
    stats.cpuDetail.submitMs = 1;
    monitor.present(frame, stats, {}, "Title", 16, 3, 2);
    monitor.freeze();
    CHECK(monitor.displayed().renderRow() == 9);
    CHECK(monitor.displayed().stages[Monitor::Solid] == 4);
    CHECK(monitor.displayed().stages[Monitor::Submit] == 2);
    monitor.freeze(true);
    CHECK(monitor.displayed().stages[Monitor::Submit] == 3);
    monitor.freeze();
    monitor.toggleRenderDetail();
    stats.cpuDetail.measuredDraws = false;
    monitor.present(frame, stats, {}, "Title", 16, 3, 2);
    CHECK_FALSE(monitor.displayed().measuredDraws);
    CHECK(monitor.displayed().renderRow() == 8);
}

TEST_CASE("Switching triangle filtering isolates live averages and survives hiding the monitor", "[runtime][monitor]")
{
    rm::RuntimeMonitor monitor;
    rm::RendererStats stats;
    rm::FrameView frame;
    monitor.toggleSubmission();
    CHECK_FALSE(monitor.filtered());
    monitor.toggleRenderDetail();
    stats.cpuDetail.measuredDraws = true;
    stats.cpuDetail.submitMs = 10;
    monitor.present(frame, stats, {}, "Title", 18, 6, 1);
    monitor.toggleSubmission();
    REQUIRE(monitor.filtered());
    frame.filterTriangles = true;
    stats.cpuDetail.submitMs = 4;
    monitor.present(frame, stats, {}, "Title", 12, 6, 1);
    CHECK(monitor.average().filtered);
    CHECK(monitor.average().ms == 12);
    CHECK(monitor.average().stages[rm::RuntimeMonitor::Submit] == 4);
    monitor.freeze(true);
    CHECK_FALSE(monitor.displayed().filtered);
    monitor.toggleSubmission();
    CHECK(monitor.filtered());
    monitor.toggle();
    CHECK(monitor.filtered());
    monitor.toggleRenderDetail();
    monitor.toggleSubmission();
    CHECK_FALSE(monitor.filtered());
}
