// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/ResizeTool.cpp
//  Description: Implementation of the Resize tool.
// =====================================================================================================================
#include "Editor/Tools/ResizeTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kHandleRadiusPixels = 5.0f;
constexpr float kGrabRadiusPixels = 12.0f;
constexpr float kSlopeSnapDegrees = 5.0f;

enum class HandleKind : uint8_t
{
    Size,  // a face of the box: changes the size along `component`
    Slope, // the top of a ramp's or stairs' high end: changes the height in whole degrees of slope
    Steps, // the edge of the lowest step: dragged along the slope, it sets how many steps fit
};

// `shift` is the part of a size change the object's origin moves by, so the opposite face stays where it is (the
// origin is at the bottom centre).
struct Handle
{
    HandleKind kind;
    glm::vec3 outward; // local direction the handle is dragged in, before scaling
    int component;     // 0 = X, 1 = Y, 2 = Z
    float shift;
    const char* name;
};

constexpr std::array<Handle, 8> kHandles{{
    {HandleKind::Size, {1.0f, 0.0f, 0.0f}, 0, 0.5f, "Width"},
    {HandleKind::Size, {-1.0f, 0.0f, 0.0f}, 0, 0.5f, "Width"},
    {HandleKind::Size, {0.0f, 1.0f, 0.0f}, 1, 0.0f, "Height"},
    {HandleKind::Size, {0.0f, -1.0f, 0.0f}, 1, 1.0f, "Height"},
    {HandleKind::Size, {0.0f, 0.0f, 1.0f}, 2, 0.5f, "Length"},
    {HandleKind::Size, {0.0f, 0.0f, -1.0f}, 2, 0.5f, "Length"},
    {HandleKind::Slope, {0.0f, 1.0f, 0.0f}, 1, 0.0f, "Slope"},
    {HandleKind::Steps, {0.0f, 0.0f, 0.0f}, 2, 0.0f, "Steps"},
}};

bool handleShown(const Handle& handle, geometry::ShapeKind kind)
{
    switch (handle.kind)
    {
    case HandleKind::Size:
        return true;
    case HandleKind::Slope:
        return geometry::hasSlope(kind);
    case HandleKind::Steps:
        return geometry::usesParameter(kind, geometry::ShapeParameter::Steps);
    }
    return false;
}

// The stairs climb from the bottom of the back (+Z) to the top of the front (-Z).
glm::vec3 slopeStart(const glm::vec3& size)
{
    return {0.0f, 0.0f, size.z * 0.5f};
}

glm::vec3 slopeLine(const glm::vec3& size)
{
    return {0.0f, size.y, -size.z};
}

// Where the handle is in the shape's local space.
glm::vec3 handlePoint(const Handle& handle, const ShapeComponent& shape)
{
    const glm::vec3& size = shape.size;
    switch (handle.kind)
    {
    case HandleKind::Slope:
        return {0.0f, size.y, -size.z * 0.5f};
    case HandleKind::Steps:
        return slopeStart(size) + slopeLine(size) / static_cast<float>(std::max(shape.steps, 1));
    case HandleKind::Size:
        break;
    }
    glm::vec3 point(0.0f, size.y * 0.5f, 0.0f);
    if (handle.component == 1)
    {
        point.y = handle.outward.y > 0.0f ? size.y : 0.0f;
    }
    else
    {
        point[handle.component] = handle.outward[handle.component] * size[handle.component] * 0.5f;
    }
    return point;
}

std::string handleLabel(const Handle& handle, const ShapeComponent& shape)
{
    switch (handle.kind)
    {
    case HandleKind::Slope:
        return std::format("Slope {:.1f} degrees", geometry::slopeDegrees(shape.size));
    case HandleKind::Steps:
        return std::format("{} steps", shape.steps);
    case HandleKind::Size:
        break;
    }
    return std::format("{} {:.2f} m", handle.name, shape.size[handle.component]);
}

glm::vec3 transformPoint(const glm::mat4& matrix, const glm::vec3& point)
{
    return glm::vec3(matrix * glm::vec4(point, 1.0f));
}

glm::vec3 transformDirection(const glm::mat4& matrix, const glm::vec3& direction)
{
    return glm::vec3(matrix * glm::vec4(direction, 0.0f));
}

struct Drag
{
    std::size_t handle = 0;
    Guid object;
    glm::vec3 startSize{1.0f};
    glm::vec3 startPosition{0.0f};
    glm::mat4 parentInverse{1.0f};
    glm::vec3 axisOrigin{0.0f}; // world point of the handle when the drag began
    glm::vec3 axisDirection{0.0f};
    float worldScale = 1.0f; // metres per unit of size along the axis
    float startParameter = 0.0f;
};

class ResizeTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kResizeToolId; }
    [[nodiscard]] const char* displayName() const override { return "Resize"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Change the size of the selected shape by dragging the handles on its faces (T).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return "Select one shape, then drag a dot on one of its faces. The opposite face stays put. Ramps and stairs "
               "also have a slope dot on their high end, and stairs a dot on the lowest step that sets how many "
               "steps there are. Hold Ctrl to resize in steps.";
    }
    [[nodiscard]] char shortcut() const override { return 'T'; }
    // A click on a handle belongs to the tool, not to the object behind it.
    [[nodiscard]] bool selectsOnClick() const override { return !m_hovered && !m_drag; }

    void onDeactivate(EditorContext& editor) override { finish(editor); }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        GameObject object = target(editor);
        if (!object.isValid() || (m_drag && object.guid() != m_drag->object))
        {
            finish(editor);
            m_hovered.reset();
            return;
        }
        const glm::mat4 world = object.worldMatrix();
        if (m_drag)
        {
            if (!input.leftDown)
            {
                finish(editor);
            }
            else if (input.ray)
            {
                drag(editor, object, *input.ray);
            }
            return;
        }
        m_hovered.reset();
        if (!input.ray)
        {
            return;
        }
        const auto& shape = object.getComponent<ShapeComponent>();
        float nearestFraction = 1.0f; // how far the pointer is from a handle, as a part of its grab radius
        for (std::size_t index = 0; index < kHandles.size(); ++index)
        {
            if (!handleShown(kHandles[index], shape.kind))
            {
                continue;
            }
            const glm::vec3 point = transformPoint(world, handlePoint(kHandles[index], shape));
            const float along = glm::dot(point - input.ray->origin, input.ray->direction);
            if (along <= 0.0f)
            {
                continue;
            }
            const float missBy = glm::length(input.ray->origin + input.ray->direction * along - point);
            const float reach = grabRadius(editor, context.view, point);
            if (missBy / reach <= nearestFraction)
            {
                m_hovered = index;
                nearestFraction = missBy / reach;
            }
        }
        if (m_hovered && input.leftPressed)
        {
            begin(editor, object, world, *m_hovered, *input.ray);
        }
    }

    void drawOverlay(ToolContext& context, ViewportOverlay& overlay) override
    {
        GameObject object = target(context.editor);
        if (!object.isValid())
        {
            return;
        }
        const glm::mat4 world = object.worldMatrix();
        const auto& shape = object.getComponent<ShapeComponent>();
        const glm::vec3& size = shape.size;
        overlay.box(glm::vec3(-size.x * 0.5f, 0.0f, -size.z * 0.5f), glm::vec3(size.x * 0.5f, size.y, size.z * 0.5f),
                    world, OverlayColor::Muted);
        for (std::size_t index = 0; index < kHandles.size(); ++index)
        {
            if (!handleShown(kHandles[index], shape.kind))
            {
                continue;
            }
            const bool active = (m_drag && m_drag->handle == index) || (!m_drag && m_hovered == index);
            const glm::vec3 point = transformPoint(world, handlePoint(kHandles[index], shape));
            overlay.dot(point, active ? kHandleRadiusPixels + 2.0f : kHandleRadiusPixels,
                        active ? OverlayColor::AccentHover : OverlayColor::Accent);
            if (active)
            {
                overlay.text(point, handleLabel(kHandles[index], shape).c_str(), OverlayColor::AccentHover);
            }
        }
    }

    void drawSettings(EditorContext& editor) override
    {
        ImGui::TextWrapped("Select one shape to see its handles. Shapes made editable have no size to change.");
        ImGui::Checkbox("Snap", &editor.gizmo.snap);
        ui::helpTooltip("Resize in steps of the Move step set for the Move tool. Hold Ctrl to snap while this is off.");
    }

private:
    // The one selected object that is a plain shape, otherwise an invalid object.
    static GameObject target(EditorContext& editor)
    {
        if (editor.selection.count() != 1 || editor.play.isPlaying())
        {
            return {};
        }
        GameObject object = editor.scene.findByGuid(editor.selection.object());
        if (!object.isValid() || !object.hasComponent<ShapeComponent>() || object.hasComponent<EditableMeshComponent>())
        {
            return {};
        }
        return object;
    }

    // Metres on screen per pixel at `point`.
    static float metresPerPixel(const EditorContext& editor, const ViewportView& view, const glm::vec3& point)
    {
        const Camera& camera = editor.camera.camera();
        const float distance = glm::length(point - camera.position);
        return distance * 2.0f * std::tan(camera.verticalFov * 0.5f) / static_cast<float>(std::max(view.height, 1U));
    }

    static float grabRadius(const EditorContext& editor, const ViewportView& view, const glm::vec3& point)
    {
        return std::max(kGrabRadiusPixels * metresPerPixel(editor, view, point), 1.0e-4f);
    }

    void begin(EditorContext& editor, GameObject& object, const glm::mat4& world, std::size_t handleIndex,
               const Ray& ray)
    {
        const Handle& handle = kHandles[handleIndex];
        const GameObject parent = object.parent();
        const auto& shape = object.getComponent<ShapeComponent>();
        Drag drag;
        drag.handle = handleIndex;
        drag.object = object.guid();
        drag.startSize = shape.size;
        drag.startPosition = object.getTransform().position;
        drag.parentInverse = glm::inverse(parent.isValid() ? parent.worldMatrix() : glm::mat4(1.0f));
        // The steps handle measures from the foot of the stairs, along their whole slope.
        const bool steps = handle.kind == HandleKind::Steps;
        drag.axisOrigin = transformPoint(world, steps ? slopeStart(shape.size) : handlePoint(handle, shape));
        const glm::vec3 axis = transformDirection(world, steps ? slopeLine(shape.size) : handle.outward);
        drag.worldScale = glm::length(axis);
        if (drag.worldScale < 1.0e-6f)
        {
            return;
        }
        drag.axisDirection = axis / drag.worldScale;
        const std::optional<float> parameter = axisParameter(drag.axisOrigin, drag.axisDirection, ray);
        if (!parameter)
        {
            return;
        }
        drag.startParameter = *parameter;
        // The drag's frames merge into one undo step between the two endEdit() calls.
        editor.history.endEdit();
        m_drag = drag;
    }

    void drag(EditorContext& editor, GameObject& object, const Ray& ray)
    {
        const Handle& handle = kHandles[m_drag->handle];
        const std::optional<float> parameter = axisParameter(m_drag->axisOrigin, m_drag->axisDirection, ray);
        if (!parameter)
        {
            return;
        }
        const GizmoSettings& settings = editor.gizmo;
        const bool snapping = settings.snap || ImGui::GetIO().KeyCtrl;
        if (handle.kind == HandleKind::Steps)
        {
            // The handle follows the pointer to where the lowest step ends; as many steps fit as that size allows.
            const float firstStep = std::max(*parameter, 1.0e-3f);
            const auto steps =
                static_cast<int32_t>(std::clamp(std::round(m_drag->worldScale / firstStep), 1.0f, 64.0f));
            const int32_t current = object.getComponent<ShapeComponent>().steps;
            if (steps != current)
            {
                std::vector<std::unique_ptr<ICommand>> commands;
                commands.push_back(
                    std::make_unique<SetPropertiesCommand>(editor.scene, editor.components, object.guid(), "Shape",
                                                           std::vector{PropertyChange{"steps", current, steps}}));
                editor.history.execute(std::make_unique<CommandGroup>("Change Steps", std::move(commands)));
            }
            return;
        }
        const float start = m_drag->startSize[handle.component];
        float size = start + (*parameter - m_drag->startParameter) / m_drag->worldScale;
        if (handle.kind == HandleKind::Slope)
        {
            const float step = snapping ? kSlopeSnapDegrees : 1.0f;
            const float degrees = std::round(geometry::slopeDegrees({0.0f, size, m_drag->startSize.z}) / step) * step;
            size = geometry::heightForSlope(m_drag->startSize.z, std::clamp(degrees, 1.0f, 80.0f));
        }
        else if (snapping && settings.moveStep > 0.0f)
        {
            size = std::round(size / settings.moveStep) * settings.moveStep;
        }
        size = std::clamp(size, geometry::kMinShapeSize, geometry::kMaxShapeSize);
        const float delta = size - start;

        glm::vec3 newSize = m_drag->startSize;
        newSize[handle.component] = size;
        const glm::vec3 shiftWorld = m_drag->axisDirection * (delta * handle.shift * m_drag->worldScale);
        const glm::vec3 newPosition = m_drag->startPosition + transformDirection(m_drag->parentInverse, shiftWorld);

        const auto& current = object.getComponent<ShapeComponent>();
        const glm::vec3 currentPosition = object.getTransform().position;
        if (current.size == newSize && currentPosition == newPosition)
        {
            return;
        }
        std::vector<std::unique_ptr<ICommand>> commands;
        commands.push_back(
            std::make_unique<SetPropertiesCommand>(editor.scene, editor.components, object.guid(), "Shape",
                                                   std::vector{PropertyChange{"size", current.size, newSize}}));
        commands.push_back(std::make_unique<SetPropertiesCommand>(
            editor.scene, editor.components, object.guid(), "Transform",
            std::vector{PropertyChange{"position", currentPosition, newPosition}}));
        editor.history.execute(std::make_unique<CommandGroup>("Resize Shape", std::move(commands)));
    }

    void finish(EditorContext& editor)
    {
        if (m_drag)
        {
            editor.history.endEdit();
            m_drag.reset();
        }
    }

    std::optional<std::size_t> m_hovered;
    std::optional<Drag> m_drag;
};

} // namespace

void registerResizeTool(ToolManager& tools)
{
    tools.add(std::make_unique<ResizeTool>());
}

} // namespace rm::editor