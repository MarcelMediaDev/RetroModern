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
    ImVec2 windowPadding;
    ImVec2 framePadding;
    ImVec2 itemSpacing;
    float windowRounding = 0.0f;
    float frameRounding = 0.0f;
    float scrollbarSize = 0.0f;
    // Outline of the selected object in the viewport (drawn in the accent colour).
    float selectionLineWidth = 0.0f;
    // The UI font; ImGui's built-in font is used when the file does not exist.
    std::filesystem::path fontFile;
    float fontSize = 0.0f;
};

[[nodiscard]] const EditorTheme& defaultTheme();

// Sets ImGui's style and font from the theme. Call with a current ImGui context, before the first frame.
void applyTheme(const EditorTheme& theme);

} // namespace rm::editor
