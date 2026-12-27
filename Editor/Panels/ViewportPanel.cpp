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
#include "Editor/Scene/Arrange.h"
#include "Editor/Scene/MaterialAssets.h"
#include "Editor/Scene/MaterialAssign.h"
#include "Editor/Scene/ModelObjects.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Tools/TerrainTool.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/CameraMarker.h"
#include "Editor/Viewport/Gizmo.h"
#include "Editor/Viewport/Overlay.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/vector_relational.hpp>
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
#include <unordered_set>
#include <vector>

namespace rm::editor
{

namespace
{

float keyAxis(ImGuiKey negative, ImGuiKey positive)
{
    return (ImGui::IsKeyDown(positive) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(negative) ? 1.0f : 0.0f);
}

// A capsule standing along the unit vector `up`: the middles of its two ends are `halfLine` away from `centre`.
void drawCapsule(ViewportOverlay& overlay, const glm::vec3& centre, const glm::vec3& up, const glm::vec3& right,
                 const glm::vec3& forward, float radius, float halfLine, OverlayColor color)
{
    const glm::vec3 offset = up * halfLine;
    for (const glm::vec3& end : {centre + offset, centre - offset})
    {
        overlay.circle(end, up, radius, color);
        overlay.circle(end, right, radius, color);
        overlay.circle(end, forward, radius, color);
    }
    for (const glm::vec3& side : {right, -right, forward, -forward})
    {
        overlay.line(centre + offset + side * radius, centre - offset + side * radius, color);
    }
}

// A character is always upright and as big as it says, whatever its scale.
void drawCharacter(ViewportOverlay& overlay, const GameObject& object)
{
    const auto* character = object.tryGetComponent<CharacterControllerComponent>();
    if (character == nullptr)
    {
        return;
    }
    const float radius = std::max(character->radius, 0.01f);
    const float height = std::max(character->height, radius * 2.0f + 0.01f);
    const glm::vec3 feet(object.worldMatrix()[3]);
    drawCapsule(overlay, feet + glm::vec3(0.0f, height * 0.5f, 0.0f), {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f},
                {0.0f, 0.0f, 1.0f}, radius, height * 0.5f - radius, OverlayColor::Muted);
}

// How far a 3D sound is heard: full volume inside the inner sphere, nothing outside the outer one.
void drawAudioRange(ViewportOverlay& overlay, const GameObject& object)
{
    const auto* source = object.tryGetComponent<AudioSourceComponent>();
    if (source == nullptr || !source->spatial)
    {
        return;
    }
    const glm::vec3 centre(object.worldMatrix()[3]);
    for (const float radius : {source->minDistance, std::max(source->maxDistance, source->minDistance)})
    {
        if (radius > 0.0f)
        {
            for (const glm::vec3& axis :
                 {glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)})
            {
                overlay.circle(centre, axis, radius, OverlayColor::Muted);
            }
        }
    }
}

// How close the player must be to use an Interactable: a ring on the floor of that radius around the object. The
// distance is really measured from the player's eyes to the surface they look at, so the ring is a guide.
void drawInteractionRange(ViewportOverlay& overlay, const GameObject& object)
{
    if (const auto* interactable = object.tryGetComponent<InteractableComponent>(); interactable != nullptr)
    {
        overlay.circle(glm::vec3(object.worldMatrix()[3]), {0.0f, 1.0f, 0.0f}, interactable->maxDistance,
                       OverlayColor::Muted);
    }
}

// The object's collider, scaled the way the physics scales it; triggers are drawn translucent.
void drawCollider(ViewportOverlay& overlay, const GameObject& object)
{
    const auto* collider = object.tryGetComponent<ColliderComponent>();
    if (collider == nullptr || collider->shape == ColliderShape::Mesh)
    {
        return; // a mesh collider is the drawn mesh itself
    }
    const OverlayColor color = collider->isTrigger ? OverlayColor::Preview : OverlayColor::Muted;
    const glm::mat4 world = object.worldMatrix();
    if (collider->shape == ColliderShape::Box)
    {
        overlay.box(collider->offset - collider->size * 0.5f, collider->offset + collider->size * 0.5f, world, color);
        return;
    }
    const glm::vec3 centre(world * glm::vec4(collider->offset, 1.0f));
    const std::array axes{glm::vec3(world[0]), glm::vec3(world[1]), glm::vec3(world[2])};
    const glm::vec3 scale(glm::length(axes[0]), glm::length(axes[1]), glm::length(axes[2]));
    if (glm::any(glm::lessThan(scale, glm::vec3(1e-4f))))
    {
        return;
    }
    if (collider->shape == ColliderShape::Sphere)
    {
        const float radius = collider->radius * std::max({scale.x, scale.y, scale.z});
        for (const glm::vec3& axis : axes)
        {
            overlay.circle(centre, glm::normalize(axis), radius, color);
        }
        return;
    }
    const float radius = collider->radius * std::max(scale.x, scale.z);
    const glm::vec3 up = glm::normalize(axes[1]);
    drawCapsule(overlay, centre, up, glm::normalize(axes[0]), glm::normalize(axes[2]), radius,
                std::max(collider->height * scale.y * 0.5f - radius, 0.0f), color);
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
    if (!m_view.begin())
    {
        return;
    }
    m_view.drawImage(m_renderer.outputTexture(view_targets::kScene));
    const glm::vec2 topLeftPoint = m_view.topLeft();
    const glm::vec2 bottomRightPoint = m_view.bottomRight();
    const ImVec2 topLeft(topLeftPoint.x, topLeftPoint.y);
    const ImVec2 bottomRight(bottomRightPoint.x, bottomRightPoint.y);

    // Inspect from the free camera without accidentally editing or picking a culled object.
    const bool readOnly = m_context.play.isPlaying() || m_context.gameCullingToggle();
    drawCameraMarkers(topLeftPoint);
    bool gizmoHasMouse = false;
    if (readOnly)
    {
        m_gizmoDragging = false;
    }
    else
    {
        drawSelectionBoxes(topLeftPoint);
        gizmoHasMouse = drawGizmo(topLeftPoint);
    }
    // Submitted before the input button, so the toolbar and the cards get the clicks on them.
    drawToolbar(topLeftPoint);
    if (!readOnly && m_context.scene.objectCount() == 0)
    {
        drawStarterCard(topLeftPoint, bottomRightPoint);
    }
    if (!readOnly)
    {
        drawFirstUseHint(topLeftPoint, bottomRightPoint);
    }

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
    IViewportTool& tool = m_context.tools.active();
    const bool canPress =
        !readOnly && hovered && !overHandle && !io.KeyAlt && !gizmoHasMouse && m_navigation == Navigation::None;
    // A click that selects is not also the tool's click: a brush would otherwise stroke and a path gain a point on
    // the object that was only being selected.
    const bool selectsHere = !readOnly && !overHandle && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !io.KeyAlt &&
                             !gizmoHasMouse && tool.selectsOnClick();
    if (selectsHere)
    {
        selectAt({io.MousePos.x - topLeft.x, io.MousePos.y - topLeft.y});
    }
    if (!readOnly && (hovered || ImGui::IsWindowFocused()) && !io.WantTextInput)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_F, false))
        {
            focusSelection(m_context);
        }
        handleToolKeys();
    }
    if (!readOnly)
    {
        runTool(topLeftPoint, canPress && !selectsHere);
        acceptDrop(topLeftPoint, bottomRightPoint);
        drawHintBar(topLeftPoint, bottomRightPoint);
    }
    navigate(hovered, static_cast<float>(m_view.height()));
}

void ViewportPanel::runTool(const glm::vec2& topLeft, bool canPress)
{
    IViewportTool& tool = m_context.tools.active();
    const ImGuiIO& io = ImGui::GetIO();
    ViewportInput input;
    input.pointer = {io.MousePos.x - topLeft.x, io.MousePos.y - topLeft.y};
    if (const std::optional<ImagePoint> imagePoint =
            viewportToImage(m_context.renderSettings, m_view.width(), m_view.height(), input.pointer))
    {
        input.ray = cameraRay(m_context.camera.camera(), *imagePoint);
    }
    input.leftPressed = canPress && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    input.leftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    input.leftReleased = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
    input.shift = io.KeyShift;
    input.ctrl = io.KeyCtrl;
    input.alt = io.KeyAlt;
    const bool keys = canPress && !io.WantTextInput;
    input.escapePressed = keys && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    input.enterPressed = keys && ImGui::IsKeyPressed(ImGuiKey_Enter, false);
    input.endPressed = keys && ImGui::IsKeyPressed(ImGuiKey_End, false);
    input.rotateLeftPressed = keys && ImGui::IsKeyPressed(ImGuiKey_LeftBracket, true);
    input.rotateRightPressed = keys && ImGui::IsKeyPressed(ImGuiKey_RightBracket, true);

    ToolContext context{m_context, ViewportView{m_view.width(), m_view.height()}};
    tool.onInput(context, input);
    ViewportOverlay overlay(*ImGui::GetWindowDrawList(), topLeft, m_context.camera.camera(), m_context.renderSettings,
                            m_view.width(), m_view.height());
    tool.drawOverlay(context, overlay);
    // Trigger volumes are always shown, since nothing else shows where they are; other colliders only when selected.
    for (const auto [entity, collider] : m_context.scene.registry().view<ColliderComponent>().each())
    {
        if (const GameObject object(&m_context.scene, entity); collider.isTrigger && object.isActiveInHierarchy())
        {
            drawCollider(overlay, object);
        }
    }
    for (const Guid& id : m_context.selection.objects())
    {
        if (const GameObject object = m_context.scene.findByGuid(id);
            object.isValid() &&
            !(object.hasComponent<ColliderComponent>() && object.getComponent<ColliderComponent>().isTrigger))
        {
            drawCollider(overlay, object);
            drawCharacter(overlay, object);
            drawAudioRange(overlay, object);
            drawInteractionRange(overlay, object);
        }
    }
}

void ViewportPanel::drawHintBar(const glm::vec2& topLeft, const glm::vec2& bottomRight)
{
    const char* hint = m_context.tools.active().hint();
    const float pad = ImGui::GetStyle().WindowPadding.x;
    const float wrap = std::max(bottomRight.x - topLeft.x - pad * 4.0f, 1.0f);
    const ImVec2 size = ImGui::CalcTextSize(hint, nullptr, false, wrap);
    const ImVec2 corner(topLeft.x + pad, bottomRight.y - size.y - pad * 2.0f);
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    drawList.AddRectFilled(ImVec2(corner.x - pad * 0.5f, corner.y - pad * 0.5f),
                           ImVec2(corner.x + size.x + pad * 0.5f, corner.y + size.y + pad * 0.5f),
                           ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.55f)), 3.0f * uiScale());
    drawList.AddText(ImGui::GetFont(), ImGui::GetFontSize(), corner,
                     ImGui::ColorConvertFloat4ToU32(defaultTheme().colors.text), hint, nullptr, wrap);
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
    // Checked before the drop as well, to tell which surface the material would go on.
    constexpr ImGuiDragDropFlags kPreview =
        ImGuiDragDropFlags_AcceptBeforeDelivery | ImGuiDragDropFlags_AcceptNoDrawDefaultRect;
    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(payloadType(ResourceKind::Material), kPreview);
        payload != nullptr && payload->DataSize == static_cast<int>(sizeof(Guid)))
    {
        Guid material;
        std::memcpy(&material, payload->Data, sizeof(Guid));
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        applyMaterial(material, {mouse.x - topLeft.x, mouse.y - topLeft.y}, payload->IsDelivery());
    }
    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(payloadType(ResourceKind::Texture), kPreview);
        payload != nullptr && payload->DataSize == static_cast<int>(sizeof(Guid)))
    {
        Guid texture;
        std::memcpy(&texture, payload->Data, sizeof(Guid));
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        applyTexture(texture, {mouse.x - topLeft.x, mouse.y - topLeft.y}, payload->IsDelivery());
    }
    ImGui::EndDragDropTarget();
}

void ViewportPanel::applyMaterial(const Guid& material, const glm::vec2& point, bool drop)
{
    const std::optional<ImagePoint> imagePoint =
        viewportToImage(m_context.renderSettings, m_view.width(), m_view.height(), point);
    if (!imagePoint)
    {
        return;
    }
    const std::optional<MaterialTarget> target =
        materialTarget(m_context.scene, m_context.resources, cameraRay(m_context.camera.camera(), *imagePoint));
    if (!target)
    {
        ImGui::SetTooltip("Drop it on a shape or a model to use it there.");
        return;
    }
    if (!drop)
    {
        ImGui::SetTooltip("%s", describeTarget(m_context.scene, *target).c_str());
        return;
    }
    if (std::unique_ptr<ICommand> command =
            assignMaterialCommand(m_context.scene, m_context.components, *target, material))
    {
        m_context.history.endEdit();
        m_context.history.execute(std::move(command));
        m_context.history.endEdit();
    }
}

void ViewportPanel::applyTexture(const Guid& texture, const glm::vec2& point, bool drop)
{
    const AssetRecord* record = m_context.assets.find(texture);
    const std::optional<ImagePoint> imagePoint =
        viewportToImage(m_context.renderSettings, m_view.width(), m_view.height(), point);
    if (record == nullptr || !imagePoint)
    {
        return;
    }
    const std::optional<MaterialTarget> target =
        materialTarget(m_context.scene, m_context.resources, cameraRay(m_context.camera.camera(), *imagePoint));
    if (!target)
    {
        ImGui::SetTooltip("Drop it on a shape or a model to make a material from it.");
        return;
    }
    if (!drop)
    {
        ImGui::SetTooltip("Make a material from this image for: %s", describeTarget(m_context.scene, *target).c_str());
        return;
    }
    // The material file is written now; the surface gets it once the asset database has imported it.
    const Result<std::string> path = materialFileForTexture(m_context.projectRoot, texture, record->path);
    if (!path)
    {
        RM_LOG_ERROR("Editor", "Could not make a material from {}: {}", record->path, path.error().message);
        return;
    }
    m_context.requestAssetRefresh(
        [this, target = *target, file = *path]
        {
            const AssetRecord* material = m_context.assets.findByPath(file);
            if (material == nullptr)
            {
                return;
            }
            if (std::unique_ptr<ICommand> command =
                    assignMaterialCommand(m_context.scene, m_context.components, target, material->id))
            {
                m_context.history.endEdit();
                m_context.history.execute(std::move(command));
                m_context.history.endEdit();
            }
        });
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

    if (m_context.inspectedCamera)
    {
        const ImU32 accent = ImGui::ColorConvertFloat4ToU32(theme.colors.accent);
        drawLines(cameraFrustumLines(*m_context.inspectedCamera, m_context.gameAspectRatio), accent, nullptr);
        drawLines(cameraMarkerLines(*m_context.inspectedCamera, m_context.gameAspectRatio), accent, nullptr);
        return;
    }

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
    const std::optional<LocalBox> box = drawnGeometry(object, m_context.resources).bounds();
    if (!box)
    {
        return;
    }
    const glm::mat4 world = object.worldMatrix();
    std::array<ImVec2, 8> corners{};
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
        const glm::vec3 local((corner & 1U) != 0 ? box->max.x : box->min.x,
                              (corner & 2U) != 0 ? box->max.y : box->min.y,
                              (corner & 4U) != 0 ? box->max.z : box->min.z);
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
    const std::optional<GizmoOperation> activeOperation = m_context.tools.active().gizmo();
    if (!activeOperation)
    {
        m_gizmoDragging = false;
        return false;
    }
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
    const bool snapToObjectsNow = settings.objectSnap && settings.operation == GizmoOperation::Move;
    if (dragging && !m_gizmoDragging)
    {
        m_context.history.endEdit();
        m_snapTargets.clear();
        m_snapMatched.clear();
        m_dragStartBox.reset();
        if (snapToObjectsNow)
        {
            std::vector<Guid> roots;
            for (const GameObject& object : objects)
            {
                roots.push_back(object.guid());
            }
            const std::unordered_set<Guid> ignored = withDescendants(m_context.scene, roots);
            for (const entt::entity entity : m_context.scene.registry().view<WorldTransformComponent>())
            {
                const GameObject other(&m_context.scene, entity);
                if (!ignored.contains(other.guid()) && other.isActiveInHierarchy())
                {
                    if (const std::optional<WorldBox> box = objectWorldBox(other, m_context.resources))
                    {
                        m_snapTargets.push_back(*box);
                    }
                }
            }
            for (const GameObject& object : objects)
            {
                if (const std::optional<WorldBox> box = subtreeBox(object, m_context.resources))
                {
                    m_dragStartBox = m_dragStartBox ? WorldBox{glm::min(m_dragStartBox->min, box->min),
                                                               glm::max(m_dragStartBox->max, box->max)}
                                                    : *box;
                }
            }
            m_dragStartPivot = glm::vec3(pivot[3]);
        }
    }
    if (changed && dragging && snapToObjectsNow && m_dragStartBox)
    {
        constexpr float kObjectSnapMetres = 0.2f;
        const glm::vec3 moved = glm::vec3(manipulated[3]) - m_dragStartPivot;
        const WorldBox moving{m_dragStartBox->min + moved, m_dragStartBox->max + moved};
        const ObjectSnap found = snapToObjects(moving, m_snapTargets, kObjectSnapMetres);
        manipulated[3] += glm::vec4(found.offset, 0.0f);
        m_snapMatched = found.matched;
    }
    if (dragging && !m_snapMatched.empty())
    {
        ViewportOverlay overlay(*ImGui::GetWindowDrawList(), topLeft, camera, m_context.renderSettings, m_view.width(),
                                m_view.height());
        for (const WorldBox& box : m_snapMatched)
        {
            overlay.box(box.min, box.max, glm::mat4(1.0f), OverlayColor::AccentHover);
        }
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

void ViewportPanel::drawToolbar(const glm::vec2& topLeft)
{
    GizmoSettings& settings = m_context.gizmo;
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    ImGui::SetCursorScreenPos(ImVec2(topLeft.x + padding.x, topLeft.y + padding.y));
    bool& inspect = m_context.gameCullingToggle();
    if (ui::toolButton("Game culling", inspect,
                       "Follow the game camera's culling while orbiting freely. Turn off to inspect the full set."))
    {
        inspect = !inspect;
    }
    ImGui::SameLine(0.0f, padding.x);
    if (inspect)
    {
        if (m_context.inspectedCamera)
        {
            const auto culled = m_renderer.stats(view_targets::kScene).culledDraws;
            ImGui::Text("%u / %zu meshes culled", culled, m_context.cullingCandidates);
        }
        else
        {
            ImGui::TextUnformatted("No active game camera");
        }
        return;
    }
    ImGui::BeginDisabled(m_context.play.isPlaying());
    const IViewportTool& active = m_context.tools.active();
    for (const std::unique_ptr<IViewportTool>& tool : m_context.tools.tools())
    {
        if (ui::toolButton(tool->displayName(), tool.get() == &active, tool->tooltip()))
        {
            m_context.tools.setActive(tool->id(), m_context);
        }
        ImGui::SameLine();
    }
    ImGui::SameLine(0.0f, padding.x);
    const bool local = settings.space == GizmoSpace::Local;
    if (ui::toolButton(local ? "Local" : "World", false,
                       "Whether the gizmo's axes follow the world or the object's own rotation (X). Scaling always "
                       "uses the object's axes."))
    {
        settings.space = local ? GizmoSpace::World : GizmoSpace::Local;
    }
    ImGui::SameLine(0.0f, padding.x * 2.0f);
    if (ui::toolButton("Snap", settings.snap,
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
    ImGui::SameLine();
    if (ui::toolButton("Surface", settings.surfaceSnap,
                       "With the Move tool, dragging a selected object (not an arrow) slides it over the surfaces "
                       "under the pointer. Right-click to also turn it to stand on them."))
    {
        settings.surfaceSnap = !settings.surfaceSnap;
    }
    if (ImGui::BeginPopupContextItem("surface options"))
    {
        ImGui::Checkbox("Turn the object to stand on the surface", &settings.alignToSurface);
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    if (ui::toolButton("Objects", settings.objectSnap,
                       "Moving with the arrows, the sides of the selection snap to the sides of nearby objects. "
                       "Duplicating puts the copy beside the original."))
    {
        settings.objectSnap = !settings.objectSnap;
    }
    ImGui::SameLine();
    drawArrangeMenu();
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, padding.x * 2.0f);
    drawPresetSwitch();
    ImGui::SameLine();
    if (ui::toolButton("?", false, "The tools, their shortcut keys and how to move the camera."))
    {
        ImGui::OpenPopup("shortcuts");
    }
    drawShortcutOverview();
}

void ViewportPanel::drawShortcutOverview()
{
    if (!ImGui::BeginPopup("shortcuts"))
    {
        return;
    }
    ImGui::TextUnformatted("Tools");
    ImGui::Separator();
    if (ImGui::BeginTable("##tools", 3, ImGuiTableFlags_SizingFixedFit))
    {
        for (const std::unique_ptr<IViewportTool>& tool : m_context.tools.tools())
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(tool->displayName());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", tool->shortcut() != '\0' ? std::string(1, tool->shortcut()).c_str() : "");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(tool->tooltip());
        }
        ImGui::EndTable();
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("Camera and keys");
    ImGui::Separator();
    ImGui::BulletText("Hold the right mouse button and press W A S D to fly; Q and E go down and up; Shift is faster.");
    ImGui::BulletText("Alt + left drag orbits. The middle button pans. The wheel zooms.");
    ImGui::BulletText("F focuses the selection. End drops the selection onto the ground. Esc goes back to Select.");
    ImGui::BulletText("Ctrl+Z undoes, Ctrl+Y redoes, Ctrl+D duplicates, Ctrl+S saves the scene.");
    ImGui::EndPopup();
}

void ViewportPanel::drawStarterCard(const glm::vec2& topLeft, const glm::vec2& bottomRight)
{
    const float scale = uiScale();
    const ImVec2 size(std::min(360.0f * scale, bottomRight.x - topLeft.x), 150.0f * scale);
    ImGui::SetCursorScreenPos(
        ImVec2((topLeft.x + bottomRight.x - size.x) * 0.5f, (topLeft.y + bottomRight.y - size.y) * 0.5f));
    if (!ImGui::BeginChild("##starter", size, ImGuiChildFlags_Borders))
    {
        ImGui::EndChild();
        return;
    }
    ImGui::TextUnformatted("This scene is empty");
    ImGui::TextWrapped("Start with some ground, then pick a shape in the Shapes panel and click to place it.");
    ImGui::Spacing();
    const float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button("Add Ground", ImVec2(width, 0.0f)))
    {
        Scene scratch;
        const Guid id = createGroundObject(scratch, m_context.camera.pivot()).guid();
        addObjectFromScratch(m_context, scratch, id, "Ground");
    }
    ImGui::SetItemTooltip("An 8 by 8 metre grass platform in front of the camera.");
    ImGui::SameLine();
    if (ImGui::Button("Add Terrain", ImVec2(width, 0.0f)))
    {
        constexpr uint32_t kCells = 64;
        Scene scratch;
        const Guid id = createTerrainObject(scratch, m_context.terrains, kCells, 1.0f, m_context.camera.pivot()).guid();
        addObjectFromScratch(m_context, scratch, id, "Terrain");
        m_context.tools.setActive(kTerrainToolId, m_context);
    }
    ImGui::SetItemTooltip("A 64 metre square of ground you can sculpt and paint with the Terrain tool.");
    ImGui::EndChild();
}

void ViewportPanel::drawFirstUseHint(const glm::vec2& topLeft, const glm::vec2& bottomRight)
{
    const IViewportTool& tool = m_context.tools.active();
    std::vector<std::string>& dismissed = m_context.guidance.dismissedHints;
    if (std::ranges::contains(dismissed, tool.id()))
    {
        return;
    }
    const float scale = uiScale();
    const float pad = ImGui::GetStyle().WindowPadding.x;
    const float width = std::min(300.0f * scale, bottomRight.x - topLeft.x - pad * 2.0f);
    // Below the toolbar, so its buttons stay reachable.
    const float top = topLeft.y + ImGui::GetFrameHeightWithSpacing() + pad * 2.0f;
    ImGui::SetCursorScreenPos(ImVec2(bottomRight.x - width - pad, top));
    if (!ImGui::BeginChild("##firstUse", ImVec2(width, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY))
    {
        ImGui::EndChild();
        return;
    }
    ImGui::TextUnformatted(tool.displayName());
    ImGui::TextWrapped("%s", tool.tooltip());
    ImGui::TextColored(defaultTheme().colors.textMuted, "How to use it is in the bar at the bottom of the view.");
    if (ImGui::Button("Got it"))
    {
        dismissed.emplace_back(tool.id());
    }
    ImGui::SetItemTooltip("Hide this hint for the %s tool. It stays hidden the next time the editor opens.",
                          tool.displayName());
    ImGui::EndChild();
}

void ViewportPanel::drawPresetSwitch()
{
    const std::span<const RenderPresetInfo> presets = renderPresets();
    const std::string preview(presets[m_context.renderPreset].name);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    if (ImGui::BeginCombo("##preset", preview.c_str()))
    {
        for (std::size_t index = 0; index < presets.size(); ++index)
        {
            const std::string name(presets[index].name);
            if (ImGui::Selectable(name.c_str(), index == m_context.renderPreset))
            {
                m_context.renderPreset = index;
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
    ImGui::SetItemTooltip("Preview in Scene View and in Game View for scenes whose Game preset is Inherit.");
}

namespace
{

// Runs the command as one undo step of its own; nothing for null.
void runArrange(EditorContext& context, std::unique_ptr<ICommand> command)
{
    if (command)
    {
        context.history.endEdit();
        context.history.execute(std::move(command));
        context.history.endEdit();
    }
}

} // namespace

void ViewportPanel::dropSelectionToGround()
{
    const std::vector<Guid> roots = selectedRoots(m_context.scene, m_context.selection);
    runArrange(m_context, dropToGroundCommand(m_context, roots));
}

void ViewportPanel::drawArrangeMenu()
{
    if (ui::toolButton("Arrange", false, "Line up, spread out or drop the selected objects."))
    {
        ImGui::OpenPopup("arrange");
    }
    if (!ImGui::BeginPopup("arrange"))
    {
        return;
    }
    const std::vector<Guid> roots = selectedRoots(m_context.scene, m_context.selection);
    constexpr std::array<const char*, 3> kAxisNames{"X", "Y", "Z"};
    constexpr std::array<const char*, 3> kAlignNames{"Lowest side", "Centre", "Highest side"};

    ImGui::BeginDisabled(roots.size() < 2);
    if (ImGui::BeginMenu("Align"))
    {
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            if (ImGui::BeginMenu(kAxisNames[axis]))
            {
                for (std::size_t to = 0; to < 3; ++to)
                {
                    if (ImGui::MenuItem(kAlignNames[to]))
                    {
                        runArrange(m_context, alignCommand(m_context, roots, m_context.selection.object(),
                                                           static_cast<Axis>(axis), static_cast<AlignTo>(to)));
                    }
                }
                ImGui::EndMenu();
            }
        }
        ImGui::EndMenu();
    }
    ui::helpTooltip("Moves the selected objects until their sides line up with those of the active (last selected) "
                    "object.");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(roots.size() < 3);
    if (ImGui::BeginMenu("Distribute evenly"))
    {
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            if (ImGui::MenuItem(kAxisNames[axis]))
            {
                runArrange(m_context, distributeCommand(m_context, roots, static_cast<Axis>(axis)));
            }
        }
        ImGui::EndMenu();
    }
    ui::helpTooltip("Spreads three or more objects with equal gaps between them. The two outermost stay where they "
                    "are.");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(roots.empty());
    if (ImGui::MenuItem("Drop to ground", "End"))
    {
        dropSelectionToGround();
    }
    ui::helpTooltip("Lowers or raises the selection until it rests on whatever is below it, or on the ground.");
    ImGui::EndDisabled();
    ImGui::EndPopup();
}

void ViewportPanel::handleToolKeys()
{
    // Q, W and E also fly the camera while the right mouse button is held.
    if (m_navigation != Navigation::None || ImGui::IsMouseDown(ImGuiMouseButton_Right) || m_gizmoDragging)
    {
        return;
    }
    // Ctrl+letter belongs to the menus (Ctrl+P plays, Ctrl+Y redoes).
    const bool menuKeys = ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyAlt;
    for (const std::unique_ptr<IViewportTool>& tool : m_context.tools.tools())
    {
        const char shortcut = tool->shortcut();
        if (!menuKeys && shortcut >= 'A' && shortcut <= 'Z' &&
            ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_A + (shortcut - 'A')), false))
        {
            m_context.tools.setActive(tool->id(), m_context);
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        m_context.tools.returnToSelect(m_context);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_End, false))
    {
        dropSelectionToGround();
    }
    GizmoSettings& settings = m_context.gizmo;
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
