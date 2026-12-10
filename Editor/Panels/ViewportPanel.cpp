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
#include "Editor/Assets/AssetCatalog.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Scene/ModelObjects.h"
#include "Editor/Scene/Selection.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Editor/Viewport/CameraMarker.h"
#include "Editor/Viewport/Gizmo.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_internal.h>

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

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
    // EditorContext starts with the Modern Low-Poly preset.
    const std::span<const RenderPresetInfo> presets = renderPresets();
    const auto modern = std::ranges::find(presets, &modernLowPolyPreset, &RenderPresetInfo::settings);
    RM_ASSERT(modern != presets.end(), "Modern Low-Poly is one of the render presets");
    m_preset = static_cast<std::size_t>(modern - presets.begin());
}

const char* ViewportPanel::displayName() const
{
    return panel_names::kViewport;
}

void ViewportPanel::onImGui()
{
    if (!m_view.begin())
    {
        return;
    }
    m_view.drawImage(m_renderer.outputTexture(view_targets::kScene));
    const glm::vec2 topLeftPoint = m_view.topLeft();
    const glm::vec2 bottomRightPoint = m_view.bottomRight();
    const ImVec2 topLeft(topLeftPoint.x, topLeftPoint.y);
    const ImVec2 bottomRight(bottomRightPoint.x, bottomRightPoint.y);

    // While playing, the view shows the running copy through the editor camera, which can still be steered; the
    // editing tools wait until Stop.
    const bool playing = m_context.play.isPlaying();
    drawCameraMarkers(topLeftPoint);
    bool gizmoHasMouse = false;
    if (playing)
    {
        m_gizmoDragging = false;
    }
    else
    {
        drawSelectionBoxes(topLeftPoint);
        gizmoHasMouse = drawGizmo(topLeftPoint);
    }
    // Submitted before the input button, so the toolbar gets the clicks on it.
    drawToolbar(topLeftPoint);

    // ImGuizmo only grabs a handle when no item was hovered in this or the previous frame, so the input button is left
    // out while the mouse rests on a handle. Once a drag starts the button takes the click, which keeps a floating
    // viewport window from moving with the drag.
    const ImGuiIO& io = ImGui::GetIO();
    const bool overHandle = gizmoHasMouse && !m_gizmoDragging && !io.KeyAlt && m_navigation == Navigation::None;
    bool hovered = false;
    if (overHandle)
    {
        hovered = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(topLeft, bottomRight);
    }
    else
    {
        // Takes the mouse buttons, so dragging in the viewport never moves the window.
        ImGui::SetCursorScreenPos(topLeft);
        ImGui::InvisibleButton("##ViewportInput", ImVec2(bottomRight.x - topLeft.x, bottomRight.y - topLeft.y),
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                                   ImGuiButtonFlags_MouseButtonMiddle);
        hovered = ImGui::IsItemHovered();
    }
    if (!playing && !overHandle && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !io.KeyAlt && !gizmoHasMouse)
    {
        selectAt({io.MousePos.x - topLeft.x, io.MousePos.y - topLeft.y});
    }
    if (!playing && (hovered || ImGui::IsWindowFocused()) && !io.WantTextInput)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_F, false))
        {
            focusSelection(m_context);
        }
        handleGizmoKeys();
    }
    if (!playing)
    {
        acceptDrop(topLeftPoint, bottomRightPoint);
    }
    navigate(hovered, static_cast<float>(m_view.height()));
}

void ViewportPanel::acceptDrop(const glm::vec2& topLeft, const glm::vec2& bottomRight)
{
    // A custom target covers the whole view, also where the gizmo leaves out the input button.
    const ImRect area(ImVec2(topLeft.x, topLeft.y), ImVec2(bottomRight.x, bottomRight.y));
    if (!ImGui::BeginDragDropTargetCustom(area, ImGui::GetID("##ViewportDrop")))
    {
        return;
    }
    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kModelPayload);
        payload != nullptr && payload->DataSize == static_cast<int>(sizeof(Guid)))
    {
        Guid asset;
        std::memcpy(&asset, payload->Data, sizeof(Guid));
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        addModel(asset, {mouse.x - topLeft.x, mouse.y - topLeft.y});
    }
    ImGui::EndDragDropTarget();
}

void ViewportPanel::addModel(const Guid& asset, const glm::vec2& point)
{
    const AssetRecord* record = m_context.assets.find(asset);
    const ModelDescription* model = m_context.assets.findModel(asset);
    if (record == nullptr || model == nullptr)
    {
        return;
    }
    const glm::vec3 pivot = m_context.camera.pivot();
    const std::optional<ImagePoint> imagePoint =
        viewportToImage(m_context.renderSettings, m_view.width(), m_view.height(), point);
    const glm::vec3 position = imagePoint ? dropPoint(m_context.scene, m_context.resources,
                                                      cameraRay(m_context.camera.camera(), *imagePoint), pivot)
                                          : pivot;
    const std::string name = pathToUtf8(pathFromUtf8(record->path).stem());
    // Built in a scratch scene and copied in by the command, so undo and redo recreate the same objects.
    Scene scratch;
    const Guid root = createModelObjects(scratch, *model, name, position).guid();
    m_context.history.execute(std::make_unique<CreateObjectsCommand>(
        m_context.scene, m_context.components, serializeObjects(scratch, std::span(&root, 1), m_context.components),
        "Add " + name));
    m_context.selection.select(root);
}

uint32_t ViewportPanel::frameWidth() const
{
    return m_view.frameWidth();
}

uint32_t ViewportPanel::frameHeight() const
{
    return m_view.frameHeight();
}

void ViewportPanel::selectAt(const glm::vec2& point)
{
    const std::optional<ImagePoint> imagePoint =
        viewportToImage(m_context.renderSettings, m_view.width(), m_view.height(), point);
    // Markers are drawn over the scene, so they win over the mesh behind them.
    std::optional<Guid> hit = imagePoint ? cameraMarkerAt(point) : std::nullopt;
    if (!hit && imagePoint)
    {
        if (const std::optional<PickHit> picked =
                pickObject(m_context.scene, m_context.resources, cameraRay(m_context.camera.camera(), *imagePoint)))
        {
            hit = picked->object;
        }
    }
    // Ctrl+click adds or removes an object, Shift+click adds one; a miss with either key held changes nothing.
    const ImGuiIO& io = ImGui::GetIO();
    Selection& selection = m_context.selection;
    if (!hit)
    {
        if (!io.KeyCtrl && !io.KeyShift)
        {
            selection.clear();
        }
    }
    else if (io.KeyCtrl)
    {
        selection.toggle(*hit);
    }
    else if (io.KeyShift)
    {
        selection.add(*hit);
    }
    else
    {
        selection.select(*hit);
    }
}

void ViewportPanel::drawCameraMarkers(const glm::vec2& topLeft)
{
    m_cameraMarkers.clear();
    const EditorTheme& theme = defaultTheme();
    const float lineWidth = theme.markerLineWidth * uiScale();
    const ImU32 edgeColor = ImGui::ColorConvertFloat4ToU32(theme.colors.border);
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const Camera& editorCamera = m_context.camera.camera();
    const auto drawLines = [&](const std::vector<LineSegment>& lines, ImU32 color, std::vector<ViewportSegment>* drawn)
    {
        for (const LineSegment& line : lines)
        {
            const std::optional<ViewportSegment> segment = projectSegmentToViewport(
                editorCamera, m_context.renderSettings, m_view.width(), m_view.height(), line.start, line.end);
            if (!segment)
            {
                continue;
            }
            const ImVec2 start(topLeft.x + segment->start.x, topLeft.y + segment->start.y);
            const ImVec2 end(topLeft.x + segment->end.x, topLeft.y + segment->end.y);
            // A dark edge keeps the line visible on light and dark backgrounds.
            drawList.AddLine(start, end, edgeColor, lineWidth * 2.5f);
            drawList.AddLine(start, end, color, lineWidth);
            if (drawn != nullptr)
            {
                drawn->push_back(*segment);
            }
        }
    };

    Scene& scene = m_context.activeScene();
    for (const auto [entity, component] : scene.registry().view<CameraComponent>().each())
    {
        const GameObject object(&scene, entity);
        if (!object.isActiveInHierarchy())
        {
            continue;
        }
        const Camera camera = sceneCamera(component, object.worldMatrix());
        const bool selected = m_context.selection.isSelected(object.guid());
        const ImVec4& color = !selected                                       ? theme.colors.text
                              : object.guid() == m_context.selection.object() ? theme.colors.accentHover
                                                                              : theme.colors.accent;
        const ImU32 lineColor = ImGui::ColorConvertFloat4ToU32(color);
        if (selected)
        {
            drawLines(cameraFrustumLines(camera, m_context.gameAspectRatio), lineColor, nullptr);
        }
        DrawnMarker& marker = m_cameraMarkers.emplace_back(DrawnMarker{.object = object.guid(), .lines = {}});
        drawLines(cameraMarkerLines(camera, m_context.gameAspectRatio), lineColor, &marker.lines);
    }
}

std::optional<Guid> ViewportPanel::cameraMarkerAt(const glm::vec2& point) const
{
    constexpr float kPickDistance = 6.0f; // pixels at 100% display scaling
    float nearest = kPickDistance * uiScale();
    std::optional<Guid> found;
    for (const DrawnMarker& marker : m_cameraMarkers)
    {
        for (const ViewportSegment& line : marker.lines)
        {
            if (const float distance = distanceToSegment(point, line); distance <= nearest)
            {
                nearest = distance;
                found = marker.object;
            }
        }
    }
    return found;
}

void ViewportPanel::drawSelectionBoxes(const glm::vec2& topLeft)
{
    for (const Guid& id : m_context.selection.objects())
    {
        drawSelectionBox(topLeft, m_context.scene.findByGuid(id), id == m_context.selection.object());
    }
}

void ViewportPanel::drawSelectionBox(const glm::vec2& topLeft, const GameObject& object, bool active)
{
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
            projectToViewport(m_context.camera.camera(), m_context.renderSettings, m_view.width(), m_view.height(),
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
    // The active object (the gizmo's pivot) stands out from the rest of the selection.
    const ImU32 color = ImGui::ColorConvertFloat4ToU32(active ? theme.colors.accentHover : theme.colors.accent);
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
        for (const std::size_t bit : {std::size_t{1}, std::size_t{2}, std::size_t{4}})
        {
            if ((corner & bit) == 0)
            {
                drawList.AddLine(corners[corner], corners[corner | bit], color, theme.selectionLineWidth * uiScale());
            }
        }
    }
}

bool ViewportPanel::drawGizmo(const glm::vec2& topLeft)
{
    // Folders have no transform. The active object is the pivot; the others follow its change.
    std::vector<GameObject> objects;
    for (const Guid& id : selectedRoots(m_context.scene, m_context.selection))
    {
        if (const GameObject object = m_context.scene.findByGuid(id); !object.isFolder())
        {
            objects.push_back(object);
        }
    }
    const std::optional<ImageRect> image = viewportImageRect(m_context.renderSettings, m_view.width(), m_view.height());
    if (objects.empty() || !image)
    {
        m_gizmoDragging = false;
        return false;
    }
    const auto active = std::ranges::find(objects, m_context.selection.object(), &GameObject::guid);
    const GameObject pivotObject = active != objects.end() ? *active : objects.back();

    const GizmoSettings& settings = m_context.gizmo;
    const Camera& camera = m_context.camera.camera();
    const glm::mat4 view = camera.viewMatrix();
    // ImGuizmo expects a conventional OpenGL projection, not the renderer's reverse-Z one.
    const glm::mat4 projection =
        glm::perspectiveRH_NO(camera.verticalFov, image->aspectRatio, camera.nearPlane, camera.farPlane);
    const glm::mat4 pivot = pivotObject.worldMatrix();
    glm::mat4 manipulated = pivot;

    ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
    switch (settings.operation)
    {
    case GizmoOperation::Move:
        operation = ImGuizmo::TRANSLATE;
        break;
    case GizmoOperation::Rotate:
        operation = ImGuizmo::ROTATE;
        break;
    case GizmoOperation::Scale:
        operation = ImGuizmo::SCALE;
        break;
    }
    ImGuizmo::MODE mode = ImGuizmo::WORLD;
    switch (settings.space)
    {
    case GizmoSpace::World:
        mode = ImGuizmo::WORLD;
        break;
    case GizmoSpace::Local:
        mode = ImGuizmo::LOCAL;
        break;
    }
    const ImGuiIO& io = ImGui::GetIO();
    const float step = snapStep(settings);
    const std::array<float, 3> snap{step, step, step};
    const bool snapping = settings.snap || io.KeyCtrl;

    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(topLeft.x + image->topLeft.x, topLeft.y + image->topLeft.y, image->size.x, image->size.y);
    // Navigating with Alt + left mouse button must not grab the gizmo.
    ImGuizmo::Enable(m_navigation == Navigation::None && !io.KeyAlt);
    const bool changed = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), operation, mode,
                                              glm::value_ptr(manipulated), nullptr, snapping ? snap.data() : nullptr);

    // Every frame of a drag runs a command; they merge into one undo step between the two endEdit() calls.
    const bool dragging = ImGuizmo::IsUsing();
    if (dragging && !m_gizmoDragging)
    {
        m_context.history.endEdit();
    }
    if (changed)
    {
        // The pivot's change, applied to every object around the pivot (scaling along the pivot's axes).
        const glm::mat4 delta = manipulated * glm::inverse(pivot);
        std::vector<std::unique_ptr<ICommand>> commands;
        for (const GameObject& object : objects)
        {
            const glm::mat4 world = object == pivotObject ? manipulated : delta * object.worldMatrix();
            const GameObject parent = object.parent();
            const glm::mat4 parentWorld = parent.isValid() ? parent.worldMatrix() : glm::mat4(1.0f);
            const TransformComponent before = object.getTransform();
            const TransformComponent after = applyGizmo(before, parentWorld, world, settings.operation);
            commands.push_back(std::make_unique<SetPropertiesCommand>(
                m_context.scene, m_context.components, object.guid(), "Transform",
                std::vector{PropertyChange{"position", before.position, after.position},
                            PropertyChange{"rotation", before.rotation, after.rotation},
                            PropertyChange{"scale", before.scale, after.scale}}));
        }
        if (commands.size() == 1)
        {
            m_context.history.execute(std::move(commands.front()));
        }
        else
        {
            const std::string name = std::format("Change Transform of {} Objects", commands.size());
            m_context.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
        }
    }
    if (!dragging && m_gizmoDragging)
    {
        m_context.history.endEdit();
    }
    m_gizmoDragging = dragging;
    return dragging || ImGuizmo::IsOver();
}

namespace
{

bool toolbarButton(const char* label, bool active, const char* tooltip)
{
    const EditorTheme& theme = defaultTheme();
    if (active)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, theme.colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme.colors.accentHover);
    }
    const bool pressed = ImGui::Button(label);
    if (active)
    {
        ImGui::PopStyleColor(2);
    }
    ImGui::SetItemTooltip("%s", tooltip);
    return pressed;
}

} // namespace

void ViewportPanel::drawToolbar(const glm::vec2& topLeft)
{
    GizmoSettings& settings = m_context.gizmo;
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    ImGui::SetCursorScreenPos(ImVec2(topLeft.x + padding.x, topLeft.y + padding.y));
    ImGui::BeginDisabled(m_context.play.isPlaying());
    if (toolbarButton("Move", settings.operation == GizmoOperation::Move, "Move the selected object (W)."))
    {
        settings.operation = GizmoOperation::Move;
    }
    ImGui::SameLine();
    if (toolbarButton("Rotate", settings.operation == GizmoOperation::Rotate, "Rotate the selected object (E)."))
    {
        settings.operation = GizmoOperation::Rotate;
    }
    ImGui::SameLine();
    if (toolbarButton("Scale", settings.operation == GizmoOperation::Scale, "Scale the selected object (R)."))
    {
        settings.operation = GizmoOperation::Scale;
    }
    ImGui::SameLine(0.0f, padding.x * 2.0f);
    const bool local = settings.space == GizmoSpace::Local;
    if (toolbarButton(local ? "Local" : "World", false,
                      "Whether the gizmo's axes follow the world or the object's own rotation (X). Scaling always "
                      "uses the object's axes."))
    {
        settings.space = local ? GizmoSpace::World : GizmoSpace::Local;
    }
    ImGui::SameLine(0.0f, padding.x * 2.0f);
    if (toolbarButton("Snap", settings.snap,
                      "Move, rotate and scale in fixed steps. Hold Ctrl to snap while this is "
                      "off. Right-click to set the steps."))
    {
        settings.snap = !settings.snap;
    }
    if (ImGui::BeginPopupContextItem("snap steps"))
    {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        ImGui::DragFloat("Move (m)", &settings.moveStep, 0.01f, 0.001f, 1000.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        ImGui::DragFloat("Rotate (degrees)", &settings.rotateStepDegrees, 0.5f, 0.1f, 180.0f, "%.1f",
                         ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        ImGui::DragFloat("Scale", &settings.scaleStep, 0.01f, 0.001f, 100.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::EndPopup();
    }
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, padding.x * 2.0f);
    drawPresetSwitch();
}

void ViewportPanel::drawPresetSwitch()
{
    const std::span<const RenderPresetInfo> presets = renderPresets();
    const std::string preview(presets[m_preset].name);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    if (ImGui::BeginCombo("##preset", preview.c_str()))
    {
        for (std::size_t index = 0; index < presets.size(); ++index)
        {
            const std::string name(presets[index].name);
            if (ImGui::Selectable(name.c_str(), index == m_preset))
            {
                m_preset = index;
                // The debug view is not part of a preset; keep the current one.
                RenderSettings chosen = presets[index].settings();
                chosen.debugView = m_context.renderSettings.debugView;
                m_context.renderSettings = chosen;
            }
            ImGui::SetItemTooltip("%.*s", static_cast<int>(presets[index].description.size()),
                                  presets[index].description.data());
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("The look the scene is rendered with. Also changes the look while playing.");
}

void ViewportPanel::handleGizmoKeys()
{
    // W and E also fly the camera while the right mouse button is held.
    if (m_navigation != Navigation::None || ImGui::IsMouseDown(ImGuiMouseButton_Right) || m_gizmoDragging)
    {
        return;
    }
    GizmoSettings& settings = m_context.gizmo;
    if (ImGui::IsKeyPressed(ImGuiKey_W, false))
    {
        settings.operation = GizmoOperation::Move;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_E, false))
    {
        settings.operation = GizmoOperation::Rotate;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_R, false))
    {
        settings.operation = GizmoOperation::Scale;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_X, false))
    {
        settings.space = settings.space == GizmoSpace::World ? GizmoSpace::Local : GizmoSpace::World;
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
    // A box around every selected object's sphere, then the sphere around that box.
    glm::vec3 low(std::numeric_limits<float>::max());
    glm::vec3 high(std::numeric_limits<float>::lowest());
    bool any = false;
    for (const Guid& id : context.selection.objects())
    {
        const GameObject object = context.scene.findByGuid(id);
        const std::optional<BoundingSphere> bounds =
            object.isValid() ? objectBounds(object, context.resources) : std::nullopt;
        if (bounds)
        {
            low = glm::min(low, bounds->center - glm::vec3(bounds->radius));
            high = glm::max(high, bounds->center + glm::vec3(bounds->radius));
            any = true;
        }
    }
    if (any)
    {
        context.camera.focus((low + high) * 0.5f, glm::length(high - low) * 0.5f);
    }
}

} // namespace rm::editor
