// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Editor/EditorPreferencesTests.cpp
//  Description: Unit tests for the saved editor settings: what is written is read back, the render look included.
// =====================================================================================================================

#include "Editor/Application/EditorPreferences.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <filesystem>

TEST_CASE("The editor remembers its settings and the render look between sessions", "[editor]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path file = directory.path() / "Preferences.txt";
    REQUIRE(rm::renderPresets().size() > 1);

    {
        rm::editor::GizmoSettings gizmo;
        rm::editor::PlaceSettings place;
        rm::editor::ui::Guidance guidance;
        std::size_t preset = 0;
        rm::editor::EditorPreferences preferences;
        preferences.load(file, gizmo, place, guidance, preset);
        gizmo.snap = true;
        gizmo.objectSnap = true;
        preset = rm::renderPresets().size() - 1;
        preferences.saveIfChanged(gizmo, place, guidance, preset);
    }

    rm::editor::GizmoSettings gizmo;
    rm::editor::PlaceSettings place;
    rm::editor::ui::Guidance guidance;
    std::size_t preset = 0;
    rm::editor::EditorPreferences preferences;
    preferences.load(file, gizmo, place, guidance, preset);
    CHECK(gizmo.snap);
    CHECK(gizmo.objectSnap);
    CHECK_FALSE(gizmo.surfaceSnap);
    CHECK(preset == rm::renderPresets().size() - 1);
}
