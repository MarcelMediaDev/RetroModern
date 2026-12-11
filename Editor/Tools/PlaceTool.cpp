// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/PlaceTool.cpp
//  Description: Implementation of the Place tool.
// =====================================================================================================================
#include "Editor/Tools/PlaceTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Scene/ModelObjects.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Components.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <imgui.h>

#include <cmath>
#include <memory>
#include <optional>

namespace rm::editor
{

namespace
{

constexpr float kYawStepDegrees = 15.0f;
constexpr float kMinGridSize = 0.05f;
constexpr float kMaxGridSize = 100.0f;

float snapped(float value, float step)
{
    return std::round(value / step) * step;
}

class PlaceTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kPlaceToolId; }
    [[nodiscard]] const char* displayName() const override { return "Place"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Place the shape chosen in the Shapes panel on the surface under the pointer (B).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return "Click to place the shape. [ and ] turn it. Escape stops placing.";
    }
    [[nodiscard]] char shortcut() const override { return 'B'; }
    [[nodiscard]] bool selectsOnClick() const override { return false; }

    void onDeactivate(EditorContext& /*editor*/) override { m_hover.reset(); }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        PlaceSettings& place = editor.place;
        if (input.rotateLeftPressed)
        {
            place.yawDegrees = wrappedYaw(place.yawDegrees + kYawStepDegrees);
        }
        if (input.rotateRightPressed)
        {
            place.yawDegrees = wrappedYaw(place.yawDegrees - kYawStepDegrees);
        }
        m_hover.reset();
        if (!input.ray)
        {
            return;
        }
        std::optional<glm::vec3> point = surfacePoint(editor.scene, editor.resources, *input.ray);
        if (!point)
        {
            return;
        }
        if (place.snapToGrid)
        {
            point->x = snapped(point->x, place.gridSize);
            point->z = snapped(point->z, place.gridSize);
        }
        m_hover = point;
        if (input.leftPressed)
        {
            placeAt(editor, *point);
        }
    }

    void drawOverlay(ToolContext& context, ViewportOverlay& overlay) override
    {
        if (!m_hover)
        {
            return;
        }
        const PlaceSettings& place = context.editor.place;
        const geometry::Bounds bounds =
            geometry::boundsOf(geometry::generateShape(geometry::shapeInfo(place.kind).defaults));
        overlay.box(bounds.min, bounds.max, placement(*m_hover, place.yawDegrees), OverlayColor::Preview);
        overlay.dot(*m_hover, 3.0f, OverlayColor::Accent);
    }

    void drawSettings(EditorContext& editor) override
    {
        PlaceSettings& place = editor.place;
        const geometry::ShapeInfo& info = geometry::shapeInfo(place.kind);
        ImGui::Text("Shape: %s", info.label);
        ui::helpTooltip("Choose another in the Shapes panel.");
        ImGui::Checkbox("Snap to grid", &place.snapToGrid);
        ui::helpTooltip("Place shapes at whole steps of the grid along the ground.");
        ImGui::BeginDisabled(!place.snapToGrid);
        ImGui::DragFloat("Grid size (m)", &place.gridSize, 0.05f, kMinGridSize, kMaxGridSize, "%.2f",
                         ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndDisabled();
        if (ImGui::Button("Turn left"))
        {
            place.yawDegrees = wrappedYaw(place.yawDegrees + kYawStepDegrees);
        }
        ImGui::SameLine();
        if (ImGui::Button("Turn right"))
        {
            place.yawDegrees = wrappedYaw(place.yawDegrees - kYawStepDegrees);
        }
        ImGui::SameLine();
        ImGui::Text("%.0f degrees", place.yawDegrees);
        ui::helpTooltip("Turns the next shape in steps of 15 degrees. [ and ] do the same in the Scene View.");
    }

private:
    static float wrappedYaw(float degrees)
    {
        return std::fmod(std::fmod(degrees, 360.0f) + 360.0f, 360.0f);
    }

    [[nodiscard]] static glm::mat4 placement(const glm::vec3& position, float yawDegrees)
    {
        return glm::rotate(glm::translate(glm::mat4(1.0f), position), glm::radians(yawDegrees),
                           glm::vec3(0.0f, 1.0f, 0.0f));
    }

    static void placeAt(EditorContext& editor, const glm::vec3& position)
    {
        const PlaceSettings& place = editor.place;
        Scene scratch;
        GameObject object = createShapeObject(scratch, place.kind, position);
        object.getTransform().rotation = glm::angleAxis(glm::radians(place.yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        addObjectFromScratch(editor, scratch, object.guid(), geometry::shapeInfo(place.kind).label);
    }

    std::optional<glm::vec3> m_hover;
};

} // namespace

void registerPlaceTool(ToolManager& tools)
{
    tools.add(std::make_unique<PlaceTool>());
}

} // namespace rm::editor