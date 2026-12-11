// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Viewport/Overlay.cpp
//  Description: Implementation of the Scene View overlay drawing.
// =====================================================================================================================

#include "Editor/Viewport/Overlay.h"

#include "Editor/UI/Theme.h"
#include "Editor/Viewport/Picking.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/mat4x4.hpp>

#include <imgui.h>

#include <cmath>

namespace rm::editor
{

ViewportOverlay::ViewportOverlay(ImDrawList& drawList, const glm::vec2& topLeft, const Camera& camera,
                                 const RenderSettings& settings, uint32_t width, uint32_t height)
    : m_drawList(drawList)
    , m_topLeft(topLeft)
    , m_camera(camera)
    , m_settings(settings)
    , m_width(width)
    , m_height(height)
{
}

std::optional<glm::vec2> ViewportOverlay::project(const glm::vec3& point) const
{
    const std::optional<glm::vec2> projected = projectToViewport(m_camera, m_settings, m_width, m_height, point);
    if (!projected)
    {
        return std::nullopt;
    }
    return *projected + m_topLeft;
}

uint32_t ViewportOverlay::colorOf(OverlayColor color) const
{
    const EditorTheme::Colors& colors = defaultTheme().colors;
    ImVec4 value = colors.accent;
    switch (color)
    {
    case OverlayColor::Accent:
        value = colors.accent;
        break;
    case OverlayColor::AccentHover:
        value = colors.accentHover;
        break;
    case OverlayColor::Preview:
        value = colors.accentHover;
        value.w = 0.55f;
        break;
    case OverlayColor::Muted:
        value = colors.textMuted;
        break;
    case OverlayColor::Warning:
        value = colors.warning;
        break;
    }
    return ImGui::ColorConvertFloat4ToU32(value);
}

void ViewportOverlay::line(const glm::vec3& start, const glm::vec3& end, OverlayColor color)
{
    const std::optional<ViewportSegment> segment =
        projectSegmentToViewport(m_camera, m_settings, m_width, m_height, start, end);
    if (!segment)
    {
        return;
    }
    const float width = defaultTheme().selectionLineWidth * uiScale();
    const ImVec2 from(m_topLeft.x + segment->start.x, m_topLeft.y + segment->start.y);
    const ImVec2 to(m_topLeft.x + segment->end.x, m_topLeft.y + segment->end.y);
    m_drawList.AddLine(from, to, ImGui::ColorConvertFloat4ToU32(defaultTheme().colors.border), width * 2.5f);
    m_drawList.AddLine(from, to, colorOf(color), width);
}

void ViewportOverlay::polyline(std::span<const glm::vec3> points, bool closed, OverlayColor color)
{
    for (std::size_t i = 0; i + 1 < points.size(); ++i)
    {
        line(points[i], points[i + 1], color);
    }
    if (closed && points.size() > 2)
    {
        line(points.back(), points.front(), color);
    }
}

void ViewportOverlay::box(const glm::vec3& min, const glm::vec3& max, const glm::mat4& toWorld, OverlayColor color)
{
    glm::vec3 corners[8];
    for (int corner = 0; corner < 8; ++corner)
    {
        const glm::vec3 local((corner & 1) != 0 ? max.x : min.x, (corner & 2) != 0 ? max.y : min.y,
                              (corner & 4) != 0 ? max.z : min.z);
        corners[corner] = glm::vec3(toWorld * glm::vec4(local, 1.0f));
    }
    for (int corner = 0; corner < 8; ++corner)
    {
        for (const int bit : {1, 2, 4})
        {
            if ((corner & bit) == 0)
            {
                line(corners[corner], corners[corner | bit], color);
            }
        }
    }
}

void ViewportOverlay::circle(const glm::vec3& center, const glm::vec3& normal, float radius, OverlayColor color)
{
    const glm::vec3 up = std::abs(normal.y) < 0.99f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 u = glm::normalize(glm::cross(up, normal));
    const glm::vec3 v = glm::cross(normal, u);
    constexpr int kSegments = 48;
    glm::vec3 previous = center + u * radius;
    for (int i = 1; i <= kSegments; ++i)
    {
        const float angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(kSegments);
        const glm::vec3 next = center + (u * std::cos(angle) + v * std::sin(angle)) * radius;
        line(previous, next, color);
        previous = next;
    }
}

void ViewportOverlay::dot(const glm::vec3& point, float radius, OverlayColor color)
{
    if (const std::optional<glm::vec2> screen = project(point))
    {
        const ImVec2 center(screen->x, screen->y);
        m_drawList.AddCircleFilled(center, radius * uiScale(), colorOf(color));
        m_drawList.AddCircle(center, radius * uiScale(), ImGui::ColorConvertFloat4ToU32(defaultTheme().colors.border));
    }
}

void ViewportOverlay::text(const glm::vec3& point, const char* label, OverlayColor color)
{
    if (const std::optional<glm::vec2> screen = project(point))
    {
        const ImVec2 position(screen->x + 8.0f * uiScale(), screen->y - ImGui::GetFontSize() * 1.2f);
        const ImVec2 size = ImGui::CalcTextSize(label);
        const float pad = 3.0f * uiScale();
        m_drawList.AddRectFilled(ImVec2(position.x - pad, position.y - pad),
                                 ImVec2(position.x + size.x + pad, position.y + size.y + pad),
                                 ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.6f)), 3.0f * uiScale());
        m_drawList.AddText(position, colorOf(color), label);
    }
}

} // namespace rm::editor
