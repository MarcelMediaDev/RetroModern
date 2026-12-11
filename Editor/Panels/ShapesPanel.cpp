// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Panels/ShapesPanel.cpp
//  Description: Implementation of the Shapes panel.
// =====================================================================================================================
#include "Editor/Panels/ShapesPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Assets/AssetCatalog.h"
#include "Editor/Tools/PlaceTool.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Geometry/Shapes.h"

#include <imgui.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace rm::editor
{

namespace
{

constexpr float kTileSize = 76.0f;

struct Tile
{
    const char* id;
    const char* label;
    uint64_t texture; // 0 until the picture is rendered
    bool chosen;
};

// A square picture with its name below it; true when it was clicked. Leaves the item as the last one, so the caller
// can add a drag source.
bool drawTile(const Tile& tile, bool sameLine)
{
    const EditorTheme& theme = defaultTheme();
    const float lineHeight = ImGui::GetTextLineHeightWithSpacing();
    if (sameLine)
    {
        ImGui::SameLine();
    }
    ImGui::PushID(tile.id);
    const ImVec2 topLeft = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("tile", ImVec2(kTileSize, kTileSize + lineHeight));
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    ImGui::PopID();

    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const ImVec4& background = tile.chosen ? theme.colors.accent
                               : hovered   ? theme.colors.surfaceHover
                                           : theme.colors.surface;
    drawList.AddRectFilled(topLeft, ImVec2(topLeft.x + kTileSize, topLeft.y + kTileSize + lineHeight),
                           ImGui::GetColorU32(background));
    const float inset = 3.0f;
    if (tile.texture != 0)
    {
        // Texture rows start at the bottom; ImGui's start at the top.
        drawList.AddImage(ImTextureRef(static_cast<ImTextureID>(tile.texture)),
                          ImVec2(topLeft.x + inset, topLeft.y + inset),
                          ImVec2(topLeft.x + kTileSize - inset, topLeft.y + kTileSize - inset), ImVec2(0.0f, 1.0f),
                          ImVec2(1.0f, 0.0f));
    }
    const ImVec2 labelSize = ImGui::CalcTextSize(tile.label);
    drawList.PushClipRect(ImVec2(topLeft.x, topLeft.y + kTileSize),
                          ImVec2(topLeft.x + kTileSize, topLeft.y + kTileSize + lineHeight), true);
    drawList.AddText(ImVec2(topLeft.x + std::max(2.0f, (kTileSize - labelSize.x) * 0.5f), topLeft.y + kTileSize),
                     ImGui::GetColorU32(theme.colors.text), tile.label);
    drawList.PopClipRect();
    return clicked;
}

} // namespace

const char* ShapesPanel::displayName() const
{
    return panel_names::kShapes;
}

void ShapesPanel::onImGui()
{
    const bool placing = m_context.tools.active().id() == kPlaceToolId;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float available = ImGui::GetContentRegionAvail().x;
    const int columns = std::max(1, static_cast<int>((available + spacing) / (kTileSize + spacing)));
    ImGui::BeginDisabled(m_context.play.isPlaying());

    if (ImGui::CollapsingHeader("Shapes", ImGuiTreeNodeFlags_DefaultOpen))
    {
        int column = 0;
        for (const geometry::ShapeInfo& info : geometry::shapeKinds())
        {
            const Tile tile{.id = info.name,
                            .label = info.label,
                            .texture = m_context.paletteThumbnails.shapeThumbnail(info.kind, m_renderer),
                            .chosen = placing && m_context.place.kind == info.kind};
            if (drawTile(tile, column > 0))
            {
                m_context.place.kind = info.kind;
                m_context.tools.setActive(kPlaceToolId, m_context);
            }
            ImGui::SetItemTooltip("%s\nClick, then click in the Scene View to place it.", info.tooltip);
            column = (column + 1) % columns;
        }
    }

    if (ImGui::CollapsingHeader("Materials", ImGuiTreeNodeFlags_DefaultOpen))
    {
        int column = 0;
        const std::span<const StarterMaterial> materials = starterMaterials();
        for (std::size_t index = 0; index < materials.size(); ++index)
        {
            const StarterMaterial& material = materials[index];
            const Tile tile{.id = material.name,
                            .label = material.name,
                            .texture = m_context.paletteThumbnails.materialThumbnail(index, m_renderer),
                            .chosen = false};
            drawTile(tile, column > 0);
            ImGui::SetItemTooltip("%s\nDrag onto a surface in the Scene View to use it there.", material.tooltip);
            if (ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload(payloadType(ResourceKind::Material), &material.id, sizeof(Guid));
                ImGui::TextUnformatted(material.name);
                ImGui::EndDragDropSource();
            }
            column = (column + 1) % columns;
        }
    }
    ImGui::EndDisabled();
}

} // namespace rm::editor