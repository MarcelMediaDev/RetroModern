// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewportPanel.cpp
//  Description: Implementation of the scene viewport panel.
// =====================================================================================================================

#include "Editor/Panels/ViewportPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <optional>

namespace rm::editor
{

namespace
{

float keyAxis(ImGuiKey negative, ImGuiKey positive)
{
    return (ImGui::IsKeyDown(positive) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(negative) ? 1.0f : 0.0f);
}

} // namespace

ViewportPanel::ViewportPanel(const Renderer& renderer, EditorContext& context)
    : m_renderer(renderer)
    , m_context(context)
{
}

const char* ViewportPanel::displayName() const
{
    return panel_names::kViewport;
}

void ViewportPanel::onImGui()
{
    const ImVec2 area = ImGui::GetContentRegionAvail();
    m_width = static_cast<uint32_t>(std::max(area.x, 0.0f));
    m_height = static_cast<uint32_t>(std::max(area.y, 0.0f));
    m_drawnInFrame = ImGui::GetFrameCount();
    if (m_width == 0 || m_height == 0)
    {
        return;
    }

    // The texture holds the previous frame, so while the panel is being resized it is stretched for one frame.
    const ImVec2 topLeft = ImGui::GetCursorScreenPos();
    const ImVec2 bottomRight(topLeft.x + area.x, topLeft.y + area.y);
    if (const uint64_t texture = m_renderer.outputTexture(); texture != 0)
    {
        // Texture rows start at the bottom; ImGui's start at the top.
        ImGui::GetWindowDrawList()->AddImage(ImTextureRef(static_cast<ImTextureID>(texture)), topLeft, bottomRight,
                                             ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    }
    drawSelectionBox({topLeft.x, topLeft.y});

    // Takes the mouse buttons, so dragging in the viewport never moves the window.
    ImGui::InvisibleButton("##ViewportInput", area,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                               ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && !io.KeyAlt)
    {
        selectAt({io.MousePos.x - topLeft.x, io.MousePos.y - topLeft.y});
    }
    if ((hovered || ImGui::IsWindowFocused()) && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F, false))
    {
        focusSelection(m_context);
    }
    navigate(hovered, area.y);
}

uint32_t ViewportPanel::frameWidth() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_width : 0;
}

uint32_t ViewportPanel::frameHeight() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_height : 0;
}

void ViewportPanel::selectAt(const glm::vec2& point)
{
    const std::optional<ImagePoint> imagePoint = viewportToImage(m_context.renderSettings, m_width, m_height, point);
    const std::optional<PickHit> hit =
        imagePoint ? pickObject(m_context.scene, m_context.resources, cameraRay(m_context.camera.camera(), *imagePoint))
                   : std::nullopt;
    if (hit)
    {
        m_context.selection.select(hit->object);
    }
    else
    {
        m_context.selection.clear();
    }
}

void ViewportPanel::drawSelectionBox(const glm::vec2& topLeft)
{
    const GameObject object = m_context.scene.findByGuid(m_context.selection.object());
    if (!object.isValid())
    {
        return;
    }
    const MeshGeometry* geometry = drawnGeometry(object, m_context.resources);
    if (geometry == nullptr)
    {
        return;
    }
    const glm::mat4 world = object.worldMatrix();
    std::array<ImVec2, 8> corners{};
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
        const glm::vec3 local((corner & 1U) != 0 ? geometry->boundsMax.x : geometry->boundsMin.x,
                              (corner & 2U) != 0 ? geometry->boundsMax.y : geometry->boundsMin.y,
                              (corner & 4U) != 0 ? geometry->boundsMax.z : geometry->boundsMin.z);
        const std::optional<glm::vec2> point =
            projectToViewport(m_context.camera.camera(), m_context.renderSettings, m_width, m_height,
                              glm::vec3(world * glm::vec4(local, 1.0f)));
        if (!point)
        {
            return; // Partly behind the camera; the box would be drawn inside out.
        }
        corners[corner] = ImVec2(topLeft.x + point->x, topLeft.y + point->y);
    }
    // Corner pairs that differ in one bit are the box's edges.
    const EditorTheme& theme = defaultTheme();
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const ImU32 color = ImGui::ColorConvertFloat4ToU32(theme.colors.accent);
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
        for (const std::size_t bit : {std::size_t{1}, std::size_t{2}, std::size_t{4}})
        {
            if ((corner & bit) == 0)
            {
                drawList.AddLine(corners[corner], corners[corner | bit], color, theme.selectionLineWidth);
            }
        }
    }
}

void ViewportPanel::navigate(bool hovered, float viewportHeight)
{
    const ImGuiIO& io = ImGui::GetIO();
    EditorCamera& camera = m_context.camera;
    if (m_navigation == Navigation::None && hovered)
    {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        {
            m_navigation = Navigation::Fly;
        }
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && io.KeyAlt)
        {
            m_navigation = Navigation::Orbit;
        }
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle))
        {
            m_navigation = Navigation::Pan;
        }
        if (io.MouseWheel != 0.0f)
        {
            camera.dolly(io.MouseWheel);
        }
    }

    const glm::vec2 mouseDelta(io.MouseDelta.x, io.MouseDelta.y);
    switch (m_navigation)
    {
    case Navigation::None:
        return;
    case Navigation::Fly:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Right))
        {
            m_navigation = Navigation::None;
            return;
        }
        camera.fly(mouseDelta,
                   {keyAxis(ImGuiKey_A, ImGuiKey_D), keyAxis(ImGuiKey_Q, ImGuiKey_E), keyAxis(ImGuiKey_S, ImGuiKey_W)},
                   io.DeltaTime, io.KeyShift);
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
        return;
    case Navigation::Orbit:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            m_navigation = Navigation::None;
            return;
        }
        camera.orbit(mouseDelta);
        return;
    case Navigation::Pan:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        {
            m_navigation = Navigation::None;
            return;
        }
        camera.pan(mouseDelta, viewportHeight);
        return;
    }
}

void focusSelection(EditorContext& context)
{
    const GameObject object = context.scene.findByGuid(context.selection.object());
    if (!object.isValid())
    {
        return;
    }
    if (const std::optional<BoundingSphere> bounds = objectBounds(object, context.resources))
    {
        context.camera.focus(bounds->center, bounds->radius);
    }
}

} // namespace rm::editor
