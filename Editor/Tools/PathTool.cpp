// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/PathTool.cpp
//  Description: Implementation of the Path tool.
// =====================================================================================================================
#include "Editor/Tools/PathTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/Viewport/Overlay.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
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

constexpr float kGrabPixels = 12.0f;
constexpr float kLinePixels = 8.0f;
constexpr float kDotRadius = 5.0f;
constexpr float kFarthestPlaneHit = 2000.0f; // metres

class PathTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kPathToolId; }
    [[nodiscard]] const char* displayName() const override { return "Path"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Lay out a road, wall, fence or boundary by clicking where its points go (P).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return m_hasTarget ? "Click to add a point. Drag a point to move it. Shift+click the line to insert one. "
                             "Ctrl+click a point to delete it."
                           : "Click a path to select it, or make one with Create > Path.";
    }
    [[nodiscard]] char shortcut() const override { return 'P'; }
    [[nodiscard]] bool selectsOnClick() const override { return !m_hasTarget; }

    void onDeactivate(EditorContext& editor) override { endDrag(editor); }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        const GameObject path = target(editor);
        m_hasTarget = path.isValid();
        m_hoverPoint.reset();
        m_hoverSegment.reset();
        m_cursor.reset();
        if (!m_hasTarget)
        {
            endDrag(editor);
            return;
        }
        const std::vector<GameObject> points = pointsOf(path);
        const glm::mat4 world = path.worldMatrix();
        m_points.clear();
        for (const GameObject& point : points)
        {
            m_points.push_back(glm::vec3(world * glm::vec4(point.getTransform().position, 1.0f)));
        }
        m_closed = path.getComponent<PathComponent>().closed;
        m_cursor = input.ray ? cursorOn(editor, path, points, *input.ray, world[3].y) : std::nullopt;

        if (m_drag)
        {
            if (!input.leftDown)
            {
                endDrag(editor);
            }
            else if (m_cursor)
            {
                movePoint(editor, path, *m_drag, *m_cursor);
            }
            return;
        }
        findHover(context, input);
        if (!input.leftPressed)
        {
            return;
        }
        if (m_hoverPoint)
        {
            const GameObject& point = points[*m_hoverPoint];
            if (input.ctrl)
            {
                deletePoint(editor, point);
            }
            else
            {
                editor.history.endEdit();
                m_drag = point.guid();
            }
        }
        else if (m_cursor)
        {
            const bool insert = input.shift && m_hoverSegment.has_value();
            addPoint(editor, path, points.size(), insert ? *m_hoverSegment + 1 : points.size(), *m_cursor);
        }
    }

    void drawOverlay(ToolContext& /*context*/, ViewportOverlay& overlay) override
    {
        if (!m_hasTarget)
        {
            return;
        }
        if (m_points.size() > 1)
        {
            overlay.polyline(m_points, m_closed, OverlayColor::Muted);
        }
        for (std::size_t index = 0; index < m_points.size(); ++index)
        {
            const bool hot = m_drag.has_value() ? false : m_hoverPoint == index;
            overlay.dot(m_points[index], kDotRadius, hot ? OverlayColor::AccentHover : OverlayColor::Accent);
            if (index == 0)
            {
                overlay.text(m_points[index], "start", OverlayColor::Muted);
            }
        }
        if (m_cursor && !m_hoverPoint && !m_drag)
        {
            overlay.dot(*m_cursor, kDotRadius, OverlayColor::Preview);
            if (!m_points.empty() && !m_hoverSegment)
            {
                overlay.line(m_points.back(), *m_cursor, OverlayColor::Preview);
            }
        }
    }

    void drawSettings(EditorContext& /*editor*/) override
    {
        ImGui::TextWrapped("Click the ground or a shape to add a point to the end of the path.");
        ImGui::TextWrapped("Drag a point to move it. Shift+click the line to insert a point. Ctrl+click a point to "
                           "delete it.");
        ImGui::TextWrapped("The points are the path's child objects in the Hierarchy, so you can also select and move "
                           "them there. Width, height and the rest are in the Inspector.");
    }

private:
    // The path being edited: the selected object when it is a path, or the path a selected point belongs to.
    static GameObject target(EditorContext& editor)
    {
        if (editor.selection.count() != 1 || editor.play.isPlaying())
        {
            return {};
        }
        const GameObject selected = editor.scene.findByGuid(editor.selection.object());
        if (!selected.isValid())
        {
            return {};
        }
        if (selected.hasComponent<PathComponent>())
        {
            return selected;
        }
        const GameObject parent = selected.parent();
        return parent.isValid() && parent.hasComponent<PathComponent>() ? parent : GameObject{};
    }

    static std::vector<GameObject> pointsOf(const GameObject& path)
    {
        std::vector<GameObject> points;
        for (const GameObject& child : path.children())
        {
            if (!child.isFolder())
            {
                points.push_back(child);
            }
        }
        return points;
    }

    // Where a click would put a point: on the nearest surface under the pointer (not the path itself), otherwise on the
    // horizontal plane through the path's origin.
    static std::optional<glm::vec3> cursorOn(EditorContext& editor, const GameObject& path,
                                             const std::vector<GameObject>& points, const Ray& ray, float planeHeight)
    {
        std::unordered_set<Guid> ignored{path.guid()};
        for (const GameObject& point : points)
        {
            ignored.insert(point.guid());
        }
        if (const std::optional<SurfacePick> pick = pickSurface(editor.scene, editor.resources, ray, ignored))
        {
            return pick->hit.point;
        }
        if (std::abs(ray.direction.y) > 1.0e-6f)
        {
            const float distance = (planeHeight - ray.origin.y) / ray.direction.y;
            if (distance > 0.0f && distance < kFarthestPlaneHit)
            {
                return ray.origin + ray.direction * distance;
            }
        }
        return std::nullopt;
    }

    void findHover(const ToolContext& context, const ViewportInput& input)
    {
        const EditorContext& editor = context.editor;
        const auto project = [&](const glm::vec3& point)
        {
            return projectToViewport(editor.camera.camera(), editor.renderSettings, context.view.width,
                                     context.view.height, point);
        };
        float nearest = kGrabPixels;
        for (std::size_t index = 0; index < m_points.size(); ++index)
        {
            if (const std::optional<glm::vec2> screen = project(m_points[index]))
            {
                const float distance = glm::distance(*screen, input.pointer);
                if (distance < nearest)
                {
                    nearest = distance;
                    m_hoverPoint = index;
                }
            }
        }
        if (m_hoverPoint)
        {
            return;
        }
        nearest = kLinePixels;
        const std::size_t spans = m_closed ? m_points.size() : (m_points.empty() ? 0 : m_points.size() - 1);
        for (std::size_t index = 0; index < spans; ++index)
        {
            const std::optional<ViewportSegment> segment = projectSegmentToViewport(
                editor.camera.camera(), editor.renderSettings, context.view.width, context.view.height, m_points[index],
                m_points[(index + 1) % m_points.size()]);
            if (segment && distanceToSegment(input.pointer, *segment) < nearest)
            {
                nearest = distanceToSegment(input.pointer, *segment);
                m_hoverSegment = index;
            }
        }
    }

    // Adds a point at `world`, as the child number `index` of the path.
    static void addPoint(EditorContext& editor, const GameObject& path, std::size_t count, std::size_t index,
                         const glm::vec3& world)
    {
        // Built as a child of a stand-in with the path's GUID, so the command attaches it to the real path.
        Scene scratch;
        const Result<GameObject> standIn = scratch.createGameObjectWithId(path.guid(), "Path");
        if (!standIn)
        {
            return;
        }
        GameObject point = scratch.createGameObject(std::format("Point {}", count + 1));
        point.setParent(*standIn, false);
        point.getTransform().position = glm::vec3(glm::inverse(path.worldMatrix()) * glm::vec4(world, 1.0f));
        const Guid id = point.guid();

        editor.history.endEdit();
        std::vector<std::unique_ptr<ICommand>> commands;
        commands.push_back(std::make_unique<CreateObjectsCommand>(
            editor.scene, editor.components, serializeObjects(scratch, std::span(&id, 1), editor.components),
            "Add Path Point"));
        if (index < count)
        {
            commands.push_back(std::make_unique<SetSiblingIndexCommand>(editor.scene, id, count, index, "Add Path Point"));
        }
        editor.history.execute(std::make_unique<CommandGroup>("Add Path Point", std::move(commands)));
        editor.history.endEdit();
    }

    static void deletePoint(EditorContext& editor, const GameObject& point)
    {
        editor.history.endEdit();
        editor.history.execute(std::make_unique<DeleteObjectsCommand>(editor.scene, editor.components,
                                                                      std::vector<Guid>{point.guid()}));
        editor.history.endEdit();
    }

    static void movePoint(EditorContext& editor, const GameObject& path, const Guid& pointId, const glm::vec3& world)
    {
        GameObject point = editor.scene.findByGuid(pointId);
        if (!point.isValid())
        {
            return;
        }
        const glm::vec3 before = point.getTransform().position;
        const glm::vec3 after(glm::inverse(path.worldMatrix()) * glm::vec4(world, 1.0f));
        if (before == after)
        {
            return;
        }
        editor.history.execute(std::make_unique<SetPropertiesCommand>(
            editor.scene, editor.components, pointId, "Transform",
            std::vector{PropertyChange{"position", before, after}}));
    }

    void endDrag(EditorContext& editor)
    {
        if (m_drag)
        {
            editor.history.endEdit();
            m_drag.reset();
        }
    }

    bool m_hasTarget = false;
    bool m_closed = false;
    std::vector<glm::vec3> m_points; // world space
    std::optional<std::size_t> m_hoverPoint;
    std::optional<std::size_t> m_hoverSegment;
    std::optional<glm::vec3> m_cursor;
    std::optional<Guid> m_drag;
};

} // namespace

void registerPathTool(ToolManager& tools)
{
    tools.add(std::make_unique<PathTool>());
}

} // namespace rm::editor