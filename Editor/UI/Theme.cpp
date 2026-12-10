// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Theme.cpp
//  Description: The default editor theme (dark, with a teal accent) and its mapping onto ImGui's style.
// =====================================================================================================================

#include "Editor/UI/Theme.h"

#include "Engine/Core/Log.h"

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

#include <system_error>

namespace rm::editor
{

namespace
{

constexpr ImVec4 rgb(int red, int green, int blue, float alpha = 1.0f)
{
    return ImVec4(static_cast<float>(red) / 255.0f, static_cast<float>(green) / 255.0f,
                  static_cast<float>(blue) / 255.0f, alpha);
}

ImVec4 withAlpha(ImVec4 color, float alpha)
{
    color.w = alpha;
    return color;
}

} // namespace

const EditorTheme& defaultTheme()
{
    static const EditorTheme theme{
        .colors =
            {
                .background = rgb(30, 31, 34),
                .surface = rgb(43, 45, 49),
                .surfaceHover = rgb(56, 59, 64),
                .border = rgb(20, 21, 23),
                .text = rgb(222, 224, 228),
                .textMuted = rgb(130, 134, 142),
                .accent = rgb(38, 166, 154),
                .accentHover = rgb(58, 190, 177),
                .accentActive = rgb(28, 136, 126),
                .warning = rgb(230, 180, 60),
                .error = rgb(230, 85, 75),
            },
        .windowPadding = ImVec2(8.0f, 8.0f),
        .framePadding = ImVec2(8.0f, 4.0f),
        .itemSpacing = ImVec2(8.0f, 6.0f),
        .windowRounding = 4.0f,
        .frameRounding = 3.0f,
        .scrollbarSize = 12.0f,
        .selectionLineWidth = 2.0f,
        .markerLineWidth = 1.5f,
        .fontFile = "C:/Windows/Fonts/segoeui.ttf",
        .fontSize = 17.0f,
    };
    return theme;
}

void loadThemeFont(const EditorTheme& theme)
{
    ImGuiIO& io = ImGui::GetIO();
    std::error_code error;
    if (std::filesystem::is_regular_file(theme.fontFile, error))
    {
        if (io.Fonts->AddFontFromFileTTF(theme.fontFile.string().c_str(), theme.fontSize) != nullptr)
        {
            return;
        }
        RM_LOG_WARN("Editor", "Could not load the UI font {}; using the built-in font", theme.fontFile.string());
    }
    io.Fonts->AddFontDefault();
}

void applyTheme(const EditorTheme& theme, float scale)
{
    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle();
    style.WindowPadding = theme.windowPadding;
    style.FramePadding = theme.framePadding;
    style.ItemSpacing = theme.itemSpacing;
    style.WindowRounding = theme.windowRounding;
    style.ChildRounding = theme.windowRounding;
    style.PopupRounding = theme.windowRounding;
    style.FrameRounding = theme.frameRounding;
    style.GrabRounding = theme.frameRounding;
    style.TabRounding = theme.frameRounding;
    style.ScrollbarRounding = theme.frameRounding;
    style.ScrollbarSize = theme.scrollbarSize;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.FontSizeBase = theme.fontSize;

    const EditorTheme::Colors& c = theme.colors;
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = c.text;
    colors[ImGuiCol_TextDisabled] = c.textMuted;
    colors[ImGuiCol_WindowBg] = c.background;
    colors[ImGuiCol_ChildBg] = c.background;
    colors[ImGuiCol_PopupBg] = c.surface;
    colors[ImGuiCol_Border] = c.border;
    colors[ImGuiCol_BorderShadow] = withAlpha(c.border, 0.0f);
    colors[ImGuiCol_FrameBg] = c.surface;
    colors[ImGuiCol_FrameBgHovered] = c.surfaceHover;
    colors[ImGuiCol_FrameBgActive] = c.surfaceHover;
    colors[ImGuiCol_TitleBg] = c.border;
    colors[ImGuiCol_TitleBgActive] = c.surface;
    colors[ImGuiCol_TitleBgCollapsed] = c.border;
    colors[ImGuiCol_MenuBarBg] = c.surface;
    colors[ImGuiCol_ScrollbarBg] = c.background;
    colors[ImGuiCol_ScrollbarGrab] = c.surfaceHover;
    colors[ImGuiCol_ScrollbarGrabHovered] = c.textMuted;
    colors[ImGuiCol_ScrollbarGrabActive] = c.accent;
    colors[ImGuiCol_CheckMark] = c.accent;
    colors[ImGuiCol_SliderGrab] = c.accent;
    colors[ImGuiCol_SliderGrabActive] = c.accentActive;
    colors[ImGuiCol_Button] = c.surfaceHover;
    colors[ImGuiCol_ButtonHovered] = c.accentHover;
    colors[ImGuiCol_ButtonActive] = c.accentActive;
    colors[ImGuiCol_Header] = withAlpha(c.accent, 0.45f);
    colors[ImGuiCol_HeaderHovered] = withAlpha(c.accent, 0.65f);
    colors[ImGuiCol_HeaderActive] = c.accent;
    colors[ImGuiCol_Separator] = c.border;
    colors[ImGuiCol_SeparatorHovered] = c.accentHover;
    colors[ImGuiCol_SeparatorActive] = c.accent;
    colors[ImGuiCol_ResizeGrip] = withAlpha(c.accent, 0.25f);
    colors[ImGuiCol_ResizeGripHovered] = withAlpha(c.accent, 0.65f);
    colors[ImGuiCol_ResizeGripActive] = c.accent;
    colors[ImGuiCol_Tab] = c.border;
    colors[ImGuiCol_TabHovered] = c.surfaceHover;
    colors[ImGuiCol_TabSelected] = c.surface;
    colors[ImGuiCol_TabSelectedOverline] = c.accent;
    colors[ImGuiCol_TabDimmed] = c.border;
    colors[ImGuiCol_TabDimmedSelected] = c.background;
    colors[ImGuiCol_TabDimmedSelectedOverline] = c.textMuted;
    colors[ImGuiCol_DockingPreview] = withAlpha(c.accent, 0.6f);
    colors[ImGuiCol_DockingEmptyBg] = c.background;
    colors[ImGuiCol_TextSelectedBg] = withAlpha(c.accent, 0.35f);
    colors[ImGuiCol_NavCursor] = c.accent;

    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;

    ImGuizmo::Style& gizmo = ImGuizmo::GetStyle();
    gizmo = ImGuizmo::Style();
    gizmo.TranslationLineThickness *= scale;
    gizmo.TranslationLineArrowSize *= scale;
    gizmo.RotationLineThickness *= scale;
    gizmo.RotationOuterLineThickness *= scale;
    gizmo.ScaleLineThickness *= scale;
    gizmo.ScaleLineCircleSize *= scale;
    gizmo.HatchedAxisLineThickness *= scale;
    gizmo.CenterCircleSize *= scale;
}

float uiScale()
{
    return ImGui::GetStyle().FontScaleDpi;
}

} // namespace rm::editor
