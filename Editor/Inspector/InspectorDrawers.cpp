// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/InspectorDrawers.cpp
//  Description: The drawer registry and the editor's own drawers.
// =====================================================================================================================

#include "Editor/Inspector/InspectorDrawers.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Inspector/InspectorRules.h"
#include "Editor/Inspector/PropertyEditor.h"
#include "Editor/Viewport/Gizmo.h"
#include "Engine/Core/Assert.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <format>
#include <memory>

namespace rm::editor
{

namespace
{

void drawLight(const ComponentDrawContext& context)
{
    // A property is shown when it does something for at least one of the selected lights.
    for (const PropertyInfo& property : context.component.type.properties)
    {
        const bool applies = std::ranges::any_of(
            context.objects, [&property](const GameObject& object)
            { return lightPropertyApplies(property.name, object.getComponent<LightComponent>().type); });
        if (applies)
        {
            context.drawProperty(property);
        }
    }
}

// Places every camera object where the Scene View's camera is, looking the same way; scale is kept.
void alignWithSceneView(const ComponentDrawContext& context)
{
    EditorContext& editor = context.editor;
    const Camera& view = editor.camera.camera();
    const glm::mat4 world = glm::translate(glm::mat4(1.0f), view.position) * glm::mat4_cast(view.rotation);
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const GameObject& object : context.objects)
    {
        const GameObject parent = object.parent();
        const glm::mat4 parentWorld = parent.isValid() ? parent.worldMatrix() : glm::mat4(1.0f);
        const TransformComponent before = object.getTransform();
        const TransformComponent moved = applyGizmo(before, parentWorld, world, GizmoOperation::Move);
        const TransformComponent after = applyGizmo(moved, parentWorld, world, GizmoOperation::Rotate);
        commands.push_back(std::make_unique<SetPropertiesCommand>(
            editor.scene, editor.components, object.guid(), "Transform",
            std::vector{PropertyChange{"position", before.position, after.position},
                        PropertyChange{"rotation", before.rotation, after.rotation}}));
    }
    editor.history.endEdit();
    const std::string name = commands.size() == 1 ? std::string("Align Camera with Scene View")
                                                  : std::format("Align {} Cameras with Scene View", commands.size());
    editor.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
    editor.history.endEdit();
}

void drawCamera(const ComponentDrawContext& context)
{
    for (const PropertyInfo& property : context.component.type.properties)
    {
        context.drawProperty(property);
    }
    PropertyEditor::beginRow("View", "");
    if (ImGui::Button("Align with Scene View", ImVec2(-FLT_MIN, 0.0f)))
    {
        alignWithSceneView(context);
    }
    ImGui::SetItemTooltip("Move and turn the camera to where the Scene View's camera is, looking the same way. "
                          "Fly the Scene View to the shot you want, then press this.");
}

void drawMeshRenderer(const ComponentDrawContext& context)
{
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (property.name == "mesh")
        {
            context.drawResourceProperty(property, ResourceKind::Mesh);
        }
        else if (property.name == "material")
        {
            context.drawResourceProperty(property, ResourceKind::Material);
        }
        else
        {
            context.drawProperty(property);
        }
    }
}

} // namespace

void InspectorDrawers::add(std::string component, ComponentDrawer drawer)
{
    RM_ASSERT(find(component) == nullptr, "A component has one inspector drawer");
    m_drawers.emplace_back(std::move(component), std::move(drawer));
}

const ComponentDrawer* InspectorDrawers::find(std::string_view component) const
{
    const auto found = std::ranges::find(m_drawers, component, &std::pair<std::string, ComponentDrawer>::first);
    return found != m_drawers.end() ? &found->second : nullptr;
}

void addBuiltinDrawers(InspectorDrawers& drawers)
{
    drawers.add("Light", drawLight);
    drawers.add("Camera", drawCamera);
    drawers.add("MeshRenderer", drawMeshRenderer);
}

} // namespace rm::editor
