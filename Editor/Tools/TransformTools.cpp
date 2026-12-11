// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/TransformTools.cpp
//  Description: Select, Move, Rotate and Scale as viewport tools.
// =====================================================================================================================

#include "Editor/Tools/TransformTools.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Scene/Arrange.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Scene/GameObject.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include <cmath>
#include <memory>
#include <optional>
#include <unordered_set>
#include <vector>

namespace rm::editor
{

namespace
{

struct TransformToolInfo
{
    std::string_view id;
    const char* name;
    const char* tooltip;
    const char* hint;
    char shortcut;
    std::optional<GizmoOperation> operation;
};

constexpr TransformToolInfo kSelect{
    "select",
    "Select",
    "Click objects to select them. Escape returns here.",
    "Click an object to select it. Ctrl+click adds or removes one, Shift+click adds one. Hold the right mouse button "
    "and use W A S D to fly.",
    'Q',
    std::nullopt};
constexpr TransformToolInfo kMove{"move",
                                  "Move",
                                  "Move the selected objects (W).",
                                  "Drag an arrow to move the selection. Hold Ctrl to move in steps.",
                                  'W',
                                  GizmoOperation::Move};
constexpr TransformToolInfo kRotate{"rotate",
                                    "Rotate",
                                    "Rotate the selected objects (E).",
                                    "Drag a ring to turn the selection. Hold Ctrl to turn in steps.",
                                    'E',
                                    GizmoOperation::Rotate};
constexpr TransformToolInfo kScale{"scale",
                                   "Scale",
                                   "Scale the selected objects (R).",
                                   "Drag a handle to resize the selection. Hold Ctrl to resize in steps.",
                                   'R',
                                   GizmoOperation::Scale};

// A tool that is a transform gizmo (or none, for Select) and the shared snapping settings.
class TransformTool final : public IViewportTool
{
public:
    explicit TransformTool(const TransformToolInfo& info)
        : m_info(info)
    {
    }

    [[nodiscard]] std::string_view id() const override { return m_info.id; }
    [[nodiscard]] const char* displayName() const override { return m_info.name; }
    [[nodiscard]] const char* tooltip() const override { return m_info.tooltip; }
    [[nodiscard]] const char* hint() const override { return m_info.hint; }
    [[nodiscard]] char shortcut() const override { return m_info.shortcut; }
    [[nodiscard]] std::optional<GizmoOperation> gizmo() const override { return m_info.operation; }

    // Dragging a selected object itself (not an arrow) slides it over the surfaces under the pointer.
    [[nodiscard]] bool selectsOnClick() const override { return !m_claimsClick && !m_drag; }

    void onDeactivate(EditorContext& editor) override { finishDrag(editor); }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        m_claimsClick = false;
        if (m_info.operation != GizmoOperation::Move)
        {
            return;
        }
        if (m_drag)
        {
            if (!input.leftDown)
            {
                finishDrag(editor);
            }
            else if (input.ray && (m_drag->moved ||
                                   glm::distance(input.pointer, m_drag->pressedAt) > ImGui::GetIO().MouseDragThreshold))
            {
                m_drag->moved = true;
                dragStep(editor, *input.ray, input.ctrl);
            }
            return;
        }
        if (!editor.gizmo.surfaceSnap || !input.ray || editor.play.isPlaying() || editor.selection.empty())
        {
            return;
        }
        const std::optional<PickHit> pick = pickObject(editor.scene, editor.resources, *input.ray);
        if (!pick)
        {
            return;
        }
        const std::vector<Guid> roots = selectedRoots(editor.scene, editor.selection);
        if (!withDescendants(editor.scene, roots).contains(pick->object))
        {
            return;
        }
        m_claimsClick = true;
        if (input.leftPressed)
        {
            beginDrag(editor, roots, *input.ray, input.pointer);
        }
    }

    void onActivate(EditorContext& editor) override
    {
        if (m_info.operation)
        {
            editor.gizmo.operation = *m_info.operation;
        }
    }

    void drawSettings(EditorContext& editor) override
    {
        if (!m_info.operation)
        {
            ImGui::TextWrapped("Select something to see what you can change about it. The Inspector shows all of its "
                               "settings.");
            return;
        }
        GizmoSettings& settings = editor.gizmo;
        bool local = settings.space == GizmoSpace::Local;
        if (ImGui::Checkbox("Follow the object's rotation", &local))
        {
            settings.space = local ? GizmoSpace::Local : GizmoSpace::World;
        }
        ui::helpTooltip("Whether the arrows point along the world's axes or along the object's own (X). Scaling "
                        "always uses the object's axes.");
        ImGui::Checkbox("Snap", &settings.snap);
        ui::helpTooltip("Move, rotate and scale in fixed steps. Hold Ctrl to snap while this is off.");
        if (m_info.operation == GizmoOperation::Move)
        {
            ImGui::Checkbox("Slide over surfaces", &settings.surfaceSnap);
            ui::helpTooltip("Drag the selected object itself (not an arrow) and it follows the surface under the "
                            "pointer.");
            ImGui::Checkbox("Stand on the surface", &settings.alignToSurface);
            ui::helpTooltip("While sliding, turn a single object so its top points away from the surface.");
            ImGui::Checkbox("Snap to objects", &settings.objectSnap);
            ui::helpTooltip("Moving with the arrows, the sides of the selection snap to the sides of nearby objects, "
                            "so walls and floors meet exactly. Duplicating puts the copy beside the original.");
        }
        if (ui::moreSettings(editor.guidance.moreSettingsOpen, "The size of the steps."))
        {
            ImGui::DragFloat("Move step (m)", &settings.moveStep, 0.01f, 0.001f, 1000.0f, "%.3f",
                             ImGuiSliderFlags_AlwaysClamp);
            ImGui::DragFloat("Rotate step (degrees)", &settings.rotateStepDegrees, 0.5f, 0.1f, 180.0f, "%.1f",
                             ImGuiSliderFlags_AlwaysClamp);
            ImGui::DragFloat("Scale step", &settings.scaleStep, 0.01f, 0.001f, 100.0f, "%.3f",
                             ImGuiSliderFlags_AlwaysClamp);
        }
    }

private:
    struct SurfaceDrag
    {
        std::vector<Guid> roots;
        std::vector<glm::mat4> startWorld; // of each root
        std::unordered_set<Guid> ignored;
        glm::vec3 primaryStart{0.0f}; // world position of the first root
        glm::vec3 grabOffset{0.0f};   // from the grabbed point to that position, along the ground
        float baseOffset = 0.0f;      // from the bottom of the first root's box up to its position
        glm::vec2 pressedAt{0.0f};    // the pointer when the drag began
        bool moved = false;           // the pointer went past the drag threshold, so a click alone moves nothing
    };

    void beginDrag(EditorContext& editor, const std::vector<Guid>& roots, const Ray& ray, const glm::vec2& pointer)
    {
        SurfaceDrag drag;
        for (const Guid& id : roots)
        {
            const GameObject object = editor.scene.findByGuid(id);
            if (object.isValid() && !object.isFolder())
            {
                drag.roots.push_back(id);
                drag.startWorld.push_back(object.worldMatrix());
            }
        }
        if (drag.roots.empty())
        {
            return;
        }
        drag.ignored = withDescendants(editor.scene, drag.roots);
        drag.primaryStart = glm::vec3(drag.startWorld.front()[3]);
        drag.pressedAt = pointer;
        // Measured on the surface behind the selection, like every drag step, so the selection stays where it is
        // until the pointer moves.
        const std::optional<SurfacePick> behind = pickSurface(editor.scene, editor.resources, ray, drag.ignored);
        const glm::vec3 grabbed = behind ? behind->hit.point : drag.primaryStart;
        drag.grabOffset = glm::vec3(drag.primaryStart.x - grabbed.x, 0.0f, drag.primaryStart.z - grabbed.z);
        const GameObject primary = editor.scene.findByGuid(drag.roots.front());
        const std::optional<WorldBox> box = subtreeBox(primary, editor.resources);
        drag.baseOffset = box ? drag.primaryStart.y - box->min.y : 0.0f;
        editor.history.endEdit();
        m_drag = std::move(drag);
    }

    void dragStep(EditorContext& editor, const Ray& ray, bool ctrl)
    {
        const std::optional<SurfacePick> pick = pickSurface(editor.scene, editor.resources, ray, m_drag->ignored);
        if (!pick)
        {
            return;
        }
        const GizmoSettings& settings = editor.gizmo;
        glm::vec3 point = pick->hit.point;
        if ((settings.snap || ctrl) && settings.moveStep > 0.0f)
        {
            point.x = std::round(point.x / settings.moveStep) * settings.moveStep;
            point.z = std::round(point.z / settings.moveStep) * settings.moveStep;
        }
        glm::mat4 change(1.0f); // applied to every root's starting world matrix
        if (settings.alignToSurface && m_drag->roots.size() == 1)
        {
            const glm::vec3 up(0.0f, 1.0f, 0.0f);
            const glm::vec3 normal = pick->hit.normal;
            glm::quat turn(1.0f, 0.0f, 0.0f, 0.0f);
            const glm::vec3 axis = glm::cross(up, normal);
            if (glm::length(axis) > 1.0e-5f)
            {
                turn = glm::angleAxis(std::acos(std::clamp(glm::dot(up, normal), -1.0f, 1.0f)), glm::normalize(axis));
            }
            else if (glm::dot(up, normal) < 0.0f)
            {
                turn = glm::angleAxis(glm::pi<float>(), glm::vec3(1.0f, 0.0f, 0.0f));
            }
            const glm::vec3 target = point + normal * m_drag->baseOffset;
            change = glm::translate(glm::mat4(1.0f), target) * glm::mat4_cast(turn) *
                     glm::translate(glm::mat4(1.0f), -m_drag->primaryStart);
        }
        else
        {
            const glm::vec3 target = point + m_drag->grabOffset + glm::vec3(0.0f, m_drag->baseOffset, 0.0f);
            change = glm::translate(glm::mat4(1.0f), target - m_drag->primaryStart);
        }
        std::vector<std::unique_ptr<ICommand>> commands;
        for (std::size_t i = 0; i < m_drag->roots.size(); ++i)
        {
            if (std::unique_ptr<ICommand> command =
                    setWorldMatrixCommand(editor, m_drag->roots[i], change * m_drag->startWorld[i]))
            {
                commands.push_back(std::move(command));
            }
        }
        if (commands.size() == 1)
        {
            editor.history.execute(std::move(commands.front()));
        }
        else if (!commands.empty())
        {
            editor.history.execute(std::make_unique<CommandGroup>("Move on Surface", std::move(commands)));
        }
    }

    void finishDrag(EditorContext& editor)
    {
        if (m_drag)
        {
            editor.history.endEdit();
            m_drag.reset();
        }
    }

    const TransformToolInfo& m_info;
    bool m_claimsClick = false;
    std::optional<SurfaceDrag> m_drag;
};

} // namespace

void registerTransformTools(ToolManager& tools)
{
    for (const TransformToolInfo* info : {&kSelect, &kMove, &kRotate, &kScale})
    {
        tools.add(std::make_unique<TransformTool>(*info));
    }
}

} // namespace rm::editor
