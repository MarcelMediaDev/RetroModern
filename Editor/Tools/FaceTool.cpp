// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/FaceTool.cpp
//  Description: Implementation of the Face tool.
// =====================================================================================================================

#include "Editor/Tools/FaceTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/GeometryCommands.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Engine/Geometry/FaceOps.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/Subdivide.h"
#include "Engine/Geometry/Validate.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace rm::editor
{

namespace
{

// Faces turned less than this from the clicked one count as the same flat area.
constexpr float kFlatAngleDegrees = 1.0f;
constexpr float kMinDistance = 0.005f; // a drag shorter than this changes nothing
constexpr float kArrowLength = 0.6f;   // metres, scaled by the object

using Segment = std::pair<glm::vec3, glm::vec3>; // in the object's space

std::vector<Segment> outlineOf(const geometry::PolyMesh& mesh, const std::vector<uint32_t>& faces)
{
    std::vector<Segment> segments;
    for (const auto& [from, to] : geometry::regionOutline(mesh, faces))
    {
        segments.emplace_back(mesh.positions[from], mesh.positions[to]);
    }
    return segments;
}

glm::vec3 transformPoint(const glm::mat4& matrix, const glm::vec3& point)
{
    return glm::vec3(matrix * glm::vec4(point, 1.0f));
}

// A group of faces and the outline drawn around them.
struct Region
{
    std::vector<uint32_t> faces;
    std::vector<Segment> outline;

    [[nodiscard]] bool contains(uint32_t face) const { return std::ranges::find(faces, face) != faces.end(); }
};

struct Drag
{
    geometry::PolyMesh start;
    glm::vec3 normal{0.0f, 1.0f, 0.0f}; // in the object's space
    glm::vec3 axisOrigin{0.0f};         // world
    glm::vec3 axisDirection{0.0f, 1.0f, 0.0f};
    float worldScale = 1.0f; // metres in the world per unit along `normal`
    float startParameter = 0.0f;
    float distance = 0.0f; // in the object's space
    bool extrude = false;
    bool changed = false;
};

class FaceTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kFaceToolId; }
    [[nodiscard]] const char* displayName() const override { return "Face"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Push or pull the faces (flat sides) of the selected shape, build new sections out of them, or split "
               "them into smaller ones (G).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return "Click a face, then drag it to push or pull it. Hold Shift while you start dragging to add a new "
               "section instead. Ctrl drags in steps.";
    }
    [[nodiscard]] char shortcut() const override { return 'G'; }
    // A click on a face belongs to the tool; a click elsewhere selects as usual.
    [[nodiscard]] bool selectsOnClick() const override { return !m_hasTarget || (!m_hoverFace && !m_drag); }

    void onDeactivate(EditorContext& editor) override
    {
        finish(editor);
        clear();
    }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        GameObject object = target(editor);
        m_hasTarget = object.isValid();
        if (!m_hasTarget || (m_object.isValid() && m_object != object.guid()))
        {
            finish(editor);
            clear();
            if (!m_hasTarget)
            {
                return;
            }
        }
        m_object = object.guid();
        const geometry::PolyMesh* mesh = meshOf(editor, object);
        if (mesh == nullptr)
        {
            return;
        }
        if (m_drag)
        {
            if (!input.leftDown)
            {
                finish(editor);
            }
            else if (input.ray)
            {
                drag(editor, object, *input.ray, input.ctrl);
            }
            return;
        }
        if (input.escapePressed)
        {
            m_selected.reset();
        }
        m_hoverFace.reset();
        if (!input.ray)
        {
            return;
        }
        const glm::mat4 inverse = glm::inverse(object.worldMatrix());
        const glm::vec3 origin = transformPoint(inverse, input.ray->origin);
        const glm::vec3 direction = glm::vec3(inverse * glm::vec4(input.ray->direction, 0.0f));
        const std::optional<geometry::FaceHit> hit = geometry::raycastFaces(*mesh, origin, direction);
        if (hit)
        {
            m_hoverFace = hit->face;
            if (m_hover.faces.empty() || !m_hover.contains(hit->face) || m_hoverRevision != revisionOf(editor, object))
            {
                m_hover.faces = region(*mesh, hit->face);
                m_hover.outline = outlineOf(*mesh, m_hover.faces);
                m_hoverRevision = revisionOf(editor, object);
            }
        }
        if (input.leftPressed)
        {
            if (hit)
            {
                if (!m_selected || !m_selected->contains(hit->face))
                {
                    m_selected = m_hover;
                    m_selectedRevision = revisionOf(editor, object);
                }
                begin(editor, object, *mesh, *input.ray, input.shift);
            }
            else
            {
                m_selected.reset();
            }
        }
    }

    void drawOverlay(ToolContext& context, ViewportOverlay& overlay) override
    {
        EditorContext& editor = context.editor;
        const GameObject object = target(editor);
        if (!object.isValid() || m_object != object.guid())
        {
            return;
        }
        const glm::mat4 world = object.worldMatrix();
        if (m_hoverFace && !m_drag && !(m_selected && m_selected->contains(*m_hoverFace)))
        {
            drawOutline(overlay, world, m_hover.outline, OverlayColor::AccentHover);
        }
        if (m_selected)
        {
            refreshSelected(editor, object);
        }
        if (!m_selected)
        {
            return;
        }
        drawOutline(overlay, world, m_selected->outline, m_drag ? OverlayColor::AccentHover : OverlayColor::Accent);
        const geometry::PolyMesh* mesh = meshOf(editor, object);
        if (mesh == nullptr)
        {
            return;
        }
        const glm::vec3 normal = geometry::regionNormal(*mesh, m_selected->faces);
        if (normal == glm::vec3(0.0f))
        {
            return;
        }
        const glm::vec3 from = transformPoint(world, geometry::regionCentre(*mesh, m_selected->faces));
        const glm::vec3 axis = glm::vec3(world * glm::vec4(normal, 0.0f));
        const glm::vec3 to = from + glm::normalize(axis) * kArrowLength;
        overlay.line(from, to, OverlayColor::Accent);
        overlay.dot(to, 5.0f, m_drag ? OverlayColor::AccentHover : OverlayColor::Accent);
        if (m_drag)
        {
            const float metres = m_drag->distance * m_drag->worldScale;
            const std::string label =
                std::format("{} {:+.2f} m", m_drag->extrude ? "New section" : "Push/Pull", metres);
            overlay.text(to, label.c_str(), m_problem.empty() ? OverlayColor::AccentHover : OverlayColor::Warning);
            if (!m_problem.empty())
            {
                overlay.text(from, m_problem.c_str(), OverlayColor::Warning);
            }
        }
    }

    void drawSettings(EditorContext& editor) override
    {
        ImGui::Checkbox("Single face", &m_singleFace);
        ui::helpTooltip("Off: a click takes the whole flat area around the face. On: only the face you click.");
        ImGui::Checkbox("Add new section", &m_extrude);
        ui::helpTooltip("Dragging builds out a new section from the face instead of moving it. Holding Shift when "
                        "you start dragging does the same.");
        ImGui::DragFloat("Distance (m)", &m_distance, 0.05f, -100.0f, 100.0f, "%.2f");
        ui::helpTooltip("How far the buttons below move the selected face. Negative digs in.");

        GameObject object = target(editor);
        if (object.isValid())
        {
            refreshSelected(editor, object);
        }
        const bool ready = object.isValid() && m_selected.has_value() && m_object == object.guid();
        ImGui::BeginDisabled(!ready);
        if (ImGui::Button("Push/Pull by distance"))
        {
            applyTyped(editor, object, false);
        }
        ui::helpTooltip("Move the selected face by the distance above. The sides next to it stretch.");
        ImGui::SameLine();
        if (ImGui::Button("Add section"))
        {
            applyTyped(editor, object, true);
        }
        ui::helpTooltip("Build a new section out of the selected face, as tall as the distance above.");
        if (ImGui::Button("Split face"))
        {
            subdivide(editor, object);
        }
        ui::helpTooltip("Split the selected face into four, so there is more to push and pull. Its neighbours get an "
                        "extra corner so nothing opens up.");
        ImGui::EndDisabled();
        if (!ready)
        {
            ImGui::TextWrapped("Select one shape and click a face to use these.");
        }
        if (!m_problem.empty() && !m_drag)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.3f, 1.0f), "%s", m_problem.c_str());
        }
        ImGui::TextWrapped("A shape becomes editable the first time you change a face. Undo goes back.");
    }

private:
    // The one selected shape (editable or not), otherwise an invalid object.
    static GameObject target(EditorContext& editor)
    {
        if (editor.selection.count() != 1 || editor.play.isPlaying())
        {
            return {};
        }
        GameObject object = editor.scene.findByGuid(editor.selection.object());
        if (!object.isValid() ||
            (!object.hasComponent<ShapeComponent>() && !object.hasComponent<EditableMeshComponent>()))
        {
            return {};
        }
        return object;
    }

    static uint64_t revisionOf(const EditorContext& editor, const GameObject& object)
    {
        return object.hasComponent<EditableMeshComponent>()
                   ? editor.geometry.revision(object.getComponent<EditableMeshComponent>().geometry)
                   : 0;
    }

    // The mesh the faces belong to: the editable mesh, or the shape's own while it has not been converted.
    const geometry::PolyMesh* meshOf(EditorContext& editor, const GameObject& object)
    {
        if (object.hasComponent<EditableMeshComponent>())
        {
            return editor.geometry.find(object.getComponent<EditableMeshComponent>().geometry);
        }
        geometry::PolyMesh generated = geometry::generateShape(object.getComponent<ShapeComponent>());
        if (generated != m_shapeMesh)
        {
            m_shapeMesh = std::move(generated);
            m_selected.reset(); // face numbers may mean something else now
            m_hover = {};
        }
        return &m_shapeMesh;
    }

    std::vector<uint32_t> region(const geometry::PolyMesh& mesh, uint32_t face) const
    {
        return m_singleFace ? std::vector<uint32_t>{face} : geometry::flatRegion(mesh, face, kFlatAngleDegrees);
    }

    // Forgets the selection when the mesh was changed by something else (undo, a brush) and redraws the outline when
    // our own edit moved it.
    void refreshSelected(EditorContext& editor, const GameObject& object)
    {
        if (!m_selected)
        {
            return;
        }
        const uint64_t revision = revisionOf(editor, object);
        if (revision == m_selectedRevision)
        {
            return;
        }
        if (revision != m_ownRevision)
        {
            m_selected.reset();
            return;
        }
        const geometry::PolyMesh* mesh = meshOf(editor, object);
        if (mesh == nullptr)
        {
            m_selected.reset();
            return;
        }
        m_selected->outline = outlineOf(*mesh, m_selected->faces);
        m_selectedRevision = revision;
    }

    static void drawOutline(ViewportOverlay& overlay, const glm::mat4& world, const std::vector<Segment>& outline,
                            OverlayColor color)
    {
        for (const auto& [from, to] : outline)
        {
            overlay.line(transformPoint(world, from), transformPoint(world, to), color);
        }
    }

    void clear()
    {
        m_object = {};
        m_selected.reset();
        m_hover = {};
        m_hoverFace.reset();
        m_problem.clear();
    }

    void begin(EditorContext& editor, const GameObject& object, const geometry::PolyMesh& mesh, const Ray& ray,
               bool shift)
    {
        const glm::vec3 normal = geometry::regionNormal(mesh, m_selected->faces);
        if (normal == glm::vec3(0.0f))
        {
            return;
        }
        const glm::mat4 world = object.worldMatrix();
        const glm::vec3 axis = glm::vec3(world * glm::vec4(normal, 0.0f));
        const float scale = glm::length(axis);
        if (scale < 1.0e-6f)
        {
            return;
        }
        Drag drag;
        drag.start = mesh;
        drag.normal = normal;
        drag.axisOrigin = transformPoint(world, geometry::regionCentre(mesh, m_selected->faces));
        drag.axisDirection = axis / scale;
        drag.worldScale = scale;
        drag.extrude = m_extrude != shift;
        const std::optional<float> parameter = axisParameter(drag.axisOrigin, drag.axisDirection, ray);
        if (!parameter)
        {
            return;
        }
        drag.startParameter = *parameter;
        m_problem.clear();
        editor.history.endEdit();
        m_drag = std::move(drag);
    }

    void drag(EditorContext& editor, GameObject& object, const Ray& ray, bool ctrl)
    {
        const std::optional<float> parameter = axisParameter(m_drag->axisOrigin, m_drag->axisDirection, ray);
        if (!parameter || !m_selected)
        {
            return;
        }
        float metres = *parameter - m_drag->startParameter;
        const GizmoSettings& settings = editor.gizmo;
        if ((settings.snap || ctrl) && settings.moveStep > 0.0f)
        {
            metres = std::round(metres / settings.moveStep) * settings.moveStep;
        }
        const float distance = metres / m_drag->worldScale;
        if (distance == m_drag->distance)
        {
            return;
        }
        m_drag->distance = distance;
        const bool tiny = std::abs(distance) < kMinDistance;
        geometry::PolyMesh after;
        if (tiny)
        {
            after = m_drag->start;
        }
        else if (m_drag->extrude)
        {
            after = geometry::extrudeFaces(m_drag->start, m_selected->faces, m_drag->normal, distance);
        }
        else
        {
            after = geometry::pushPullFaces(m_drag->start, m_selected->faces, m_drag->normal, distance);
        }
        if (tiny && !m_drag->changed)
        {
            return;
        }
        if (commit(editor, object, m_drag->start, std::move(after), m_drag->extrude ? "Add Section" : "Push/Pull"))
        {
            m_drag->changed = true;
        }
    }

    void finish(EditorContext& editor)
    {
        if (m_drag)
        {
            editor.history.endEdit();
            m_drag.reset();
        }
    }

    // Replaces the object's mesh (making the shape editable first when it is not), as one command that merges with the
    // others of the same drag. False, with the reason in m_problem, when the result would not be a valid mesh.
    bool commit(EditorContext& editor, GameObject& object, const geometry::PolyMesh& before, geometry::PolyMesh after,
                std::string name)
    {
        if (const Result<void> valid = geometry::validate(after); !valid)
        {
            m_problem = valid.error().message;
            return false;
        }
        m_problem.clear();
        if (!object.hasComponent<EditableMeshComponent>())
        {
            editor.history.endEdit();
            editor.history.execute(
                std::make_unique<MakeEditableCommand>(editor.scene, editor.geometry, object.guid(), before));
            editor.history.endEdit();
        }
        const Guid geometryId = object.getComponent<EditableMeshComponent>().geometry;
        editor.history.execute(std::make_unique<ReplaceGeometryCommand>(editor.geometry, geometryId, before,
                                                                        std::move(after), std::move(name)));
        m_ownRevision = editor.geometry.revision(geometryId);
        return true;
    }

    // One undo step for a typed distance.
    void applyTyped(EditorContext& editor, GameObject& object, bool extrude)
    {
        const geometry::PolyMesh* mesh = meshOf(editor, object);
        if (mesh == nullptr || !m_selected || std::abs(m_distance) < kMinDistance)
        {
            return;
        }
        const geometry::PolyMesh before = *mesh;
        const std::vector<uint32_t> faces = m_selected->faces;
        const glm::vec3 normal = geometry::regionNormal(before, faces);
        if (normal == glm::vec3(0.0f))
        {
            return;
        }
        geometry::PolyMesh after = extrude ? geometry::extrudeFaces(before, faces, normal, m_distance)
                                           : geometry::pushPullFaces(before, faces, normal, m_distance);
        editor.history.endEdit();
        commit(editor, object, before, std::move(after), extrude ? "Add Section" : "Push/Pull");
        editor.history.endEdit();
    }

    void subdivide(EditorContext& editor, GameObject& object)
    {
        const geometry::PolyMesh* mesh = meshOf(editor, object);
        if (mesh == nullptr || !m_selected)
        {
            return;
        }
        const geometry::PolyMesh before = *mesh;
        geometry::PolyMesh after = geometry::subdivideFaces(before, m_selected->faces);
        editor.history.endEdit();
        if (commit(editor, object, before, std::move(after), "Split Faces"))
        {
            m_selected.reset(); // the faces have new numbers
            m_hover = {};
        }
        editor.history.endEdit();
    }

    bool m_singleFace = false;
    bool m_extrude = false;
    float m_distance = 1.0f;

    bool m_hasTarget = false;
    Guid m_object;
    geometry::PolyMesh m_shapeMesh; // the shape's polygons while it is not editable
    std::optional<uint32_t> m_hoverFace;
    Region m_hover;
    uint64_t m_hoverRevision = 0;
    std::optional<Region> m_selected;
    uint64_t m_selectedRevision = 0; // of the mesh the outline was made for
    uint64_t m_ownRevision = 0;      // of the mesh after our last change
    std::optional<Drag> m_drag;
    std::string m_problem;
};

} // namespace

void registerFaceTool(ToolManager& tools)
{
    tools.add(std::make_unique<FaceTool>());
}

} // namespace rm::editor
