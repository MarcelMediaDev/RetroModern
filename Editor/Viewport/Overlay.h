// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Viewport/Overlay.h
//  Description: Draws world-space lines, outlines and labels over the Scene View with ImGui's draw list, for tools
//               (placement previews, handles, brush circles).
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <optional>
#include <span>

struct ImDrawList;

namespace rm::editor
{

// Colours of the overlay, taken from the editor theme.
enum class OverlayColor : uint8_t
{
    Accent,      // the thing the tool acts on
    AccentHover, // the active or hovered part
    Preview,     // a translucent look at what will happen
    Muted,       // guides
    Warning,     // something that cannot be done
};

class ViewportOverlay
{
public:
    // `topLeft` is the view's top-left corner on screen, `width` x `height` its size in pixels.
    ViewportOverlay(ImDrawList& drawList, const glm::vec2& topLeft, const Camera& camera,
                    const RenderSettings& settings, uint32_t width, uint32_t height);

    // Where a world point is on screen (absolute screen pixels); empty behind the camera.
    [[nodiscard]] std::optional<glm::vec2> project(const glm::vec3& point) const;

    // Lines are cut at the camera's near plane and drawn with a dark edge so they show on any background.
    void line(const glm::vec3& start, const glm::vec3& end, OverlayColor color);
    void polyline(std::span<const glm::vec3> points, bool closed, OverlayColor color);
    // The 12 edges of the box [min, max] in the space of `toWorld`.
    void box(const glm::vec3& min, const glm::vec3& max, const glm::mat4& toWorld, OverlayColor color);
    // A circle of `radius` metres around `center`, lying in the plane with the given normal.
    void circle(const glm::vec3& center, const glm::vec3& normal, float radius, OverlayColor color);
    // A filled dot of `radius` pixels.
    void dot(const glm::vec3& point, float radius, OverlayColor color);
    // A short label beside the point.
    void text(const glm::vec3& point, const char* label, OverlayColor color);

private:
    [[nodiscard]] uint32_t colorOf(OverlayColor color) const;

    ImDrawList& m_drawList;
    glm::vec2 m_topLeft;
    const Camera& m_camera;
    const RenderSettings& m_settings;
    uint32_t m_width;
    uint32_t m_height;
};

} // namespace rm::editor
