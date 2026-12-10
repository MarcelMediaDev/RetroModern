// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Theme.h
//  Description: The editor's design tokens (colours, spacing, rounding, font) and applying them to Dear ImGui.
//               Panels take every colour and size from here instead of using literals.
// =====================================================================================================================

#pragma once

#include <imgui.h>

#include <filesystem>

namespace rm::editor
{

struct EditorTheme
{
    struct Colors
    {
        ImVec4 background;   // window and panel backgrounds
        ImVec4 surface;      // title bars, headers and input fields
        ImVec4 surfaceHover; // hovered surfaces
        ImVec4 border;
        ImVec4 text;
        ImVec4 textMuted; // hints and disabled text
        ImVec4 accent;    // active tabs, checkmarks, sliders, selection
        ImVec4 accentHover;
        ImVec4 accentActive;
        ImVec4 warning;
        ImVec4 error;
    };

    Colors colors;
    // Sizes are in pixels at 100% display scaling; applyTheme multiplies them by the UI scale. Code drawing with
    // ImGui reads the scaled values from ImGui::GetStyle(), and multiplies other sizes by uiScale().
    ImVec2 windowPadding;
    ImVec2 framePadding;
    ImVec2 itemSpacing;
    float windowRounding = 0.0f;
    float frameRounding = 0.0f;
    float scrollbarSize = 0.0f;
    // Outline of the selected object in the viewport (drawn in the accent colour).
    float selectionLineWidth = 0.0f;
    // Lines of objects without a mesh shown in the viewport, such as cameras (text colour on a border-colour edge).
    float markerLineWidth = 0.0f;
    // The UI font; ImGui's built-in font is used when the file does not exist.
    std::filesystem::path fontFile;
    float fontSize = 0.0f;
};

[[nodiscard]] const EditorTheme& defaultTheme();

// Adds the theme's font to ImGui's atlas. Call once with a current ImGui context, before the first frame.
void loadThemeFont(const EditorTheme& theme);

// Sets ImGui's and ImGuizmo's style from the theme with every size and the font multiplied by `scale` (the window's
// display scale, 1.5 at 150%). May be called again between frames when the scale changes.
void applyTheme(const EditorTheme& theme, float scale);

// The scale the theme was last applied with.
[[nodiscard]] float uiScale();

} // namespace rm::editor
