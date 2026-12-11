// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/BrushTool.cpp
//  Description: Implementation of the Brush tool.
// =====================================================================================================================
#include "Editor/Tools/BrushTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/GeometryCommands.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Geometry/Brush.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/Subdivide.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kMinRadius = 0.1f;
constexpr float kMaxRadius = 25.0f;
constexpr float kRadiusStep = 1.15f;
constexpr float kMaxStepSeconds = 0.05f; // a slow frame must not make a big jump
constexpr uint32_t kConversionFaces = 6000; // faces a shape is subdivided to when it becomes editable
constexpr double kNoticeSeconds = 6.0;

struct KindInfo
{
    geometry::BrushKind kind;
    const char* label;
    const char* tooltip;
};

constexpr std::array<KindInfo, 4> kKinds{{
    {geometry::BrushKind::Raise, "Raise", "Push the surface up where you drag. Hold Ctrl to dig down instead."},
    {geometry::BrushKind::Smooth, "Smooth", "Even out bumps and dents."},
    {geometry::BrushKind::Flatten, "Flatten",
     "Level the surface to the height where you started dragging."},
    {geometry::BrushKind::Inflate, "Inflate", "Swell the surface outwards. Hold Ctrl to shrink it instead."},
}};

struct DetailInfo
{
    const char* label;
    float edgeLength; // metres
};

constexpr std::array<DetailInfo, 3> kDetails{{{"Fine (25 cm)", 0.25f}, {"Medium (50 cm)", 0.5f}, {"Coarse (1 m)", 1.0f}}};

class BrushTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kBrushToolId; }
    [[nodiscard]] const char* displayName() const override { return "Brush"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Shape the selected shape like clay: raise, smooth, flatten or inflate it (U).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return "Select a shape, then drag over it. Hold Ctrl for the opposite. [ and ] change the size.";
    }
    [[nodiscard]] char shortcut() const override { return 'U'; }
    // Clicks pick the shape to work on until there is one.
    [[nodiscard]] bool selectsOnClick() const override { return !m_hasTarget; }

    void onDeactivate(EditorContext& editor) override { endStroke(editor); }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        EditorContext& editor = context.editor;
        const GameObject object = target(editor);
        m_hasTarget = object.isValid();
        if (!m_hasTarget || (m_stroke && m_stroke->object != object.guid()))
        {
            endStroke(editor);
            m_hover.reset();
            return;
        }
        if (input.rotateLeftPressed)
        {
            m_settings.radius = std::max(m_settings.radius / kRadiusStep, kMinRadius);
        }
        if (input.rotateRightPressed)
        {
            m_settings.radius = std::min(m_settings.radius * kRadiusStep, kMaxRadius);
        }
        m_hover = input.ray ? raycastObject(editor.scene, editor.resources, object.guid(), *input.ray) : std::nullopt;

        if (m_stroke)
        {
            if (!input.leftDown)
            {
                endStroke(editor);
            }
            else if (m_hover)
            {
                step(editor, object, *m_hover, input.ctrl);
            }
            return;
        }
        if (input.leftPressed && m_hover)
        {
            beginStroke(editor, object, *m_hover, input.ctrl);
        }
    }

    void drawOverlay(ToolContext& context, ViewportOverlay& overlay) override
    {
        if (m_hover && m_hasTarget)
        {
            overlay.circle(m_hover->point, m_hover->normal, m_settings.radius, OverlayColor::Accent);
            if (m_settings.softness < 1.0f)
            {
                overlay.circle(m_hover->point, m_hover->normal, m_settings.radius * (1.0f - m_settings.softness),
                               OverlayColor::Muted);
            }
            if (ImGui::GetTime() < m_noticeUntil)
            {
                overlay.text(m_hover->point, "Now an editable shape. Undo, or Reset to Shape, to go back.",
                             OverlayColor::AccentHover);
            }
        }
        (void)context;
    }

    void drawSettings(EditorContext& editor) override
    {
        for (const KindInfo& info : kKinds)
        {
            if (ImGui::RadioButton(info.label, m_settings.kind == info.kind))
            {
                m_settings.kind = info.kind;
            }
            ImGui::SetItemTooltip("%s", info.tooltip);
        }
        ImGui::SliderFloat("Size (m)", &m_settings.radius, kMinRadius, kMaxRadius, "%.2f",
                           ImGuiSliderFlags_Logarithmic);
        ui::helpTooltip("How wide the brush is. [ and ] change it in the Scene View.");
        ImGui::SliderFloat("Strength", &m_settings.strength, 0.05f, 4.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
        ui::helpTooltip("How fast the surface changes while you drag.");
        ImGui::SliderFloat("Softness", &m_settings.softness, 0.0f, 1.0f, "%.2f");
        ui::helpTooltip("0 changes everything inside the circle equally; 1 fades out from the centre.");
        ImGui::Checkbox("Opposite", &m_opposite);
        ui::helpTooltip("Dig instead of raise, shrink instead of inflate. Holding Ctrl does the same.");
        if (ui::moreSettings(editor.guidance.moreSettingsOpen, "Detail of shapes that become editable."))
        {
            if (ImGui::BeginCombo("Face size", kDetails[m_detail].label))
            {
                for (std::size_t index = 0; index < kDetails.size(); ++index)
                {
                    if (ImGui::Selectable(kDetails[index].label, index == m_detail))
                    {
                        m_detail = index;
                    }
                }
                ImGui::EndCombo();
            }
            ui::helpTooltip("A shape is cut into faces of about this size the first time a brush touches it. Finer "
                            "faces allow smoother hills but make the shape heavier.");
        }
        ImGui::TextWrapped("A shape becomes editable the first time you use a brush on it. Undo goes back.");
    }

private:
    struct Stroke
    {
        Guid object;
        Guid geometry;
        glm::vec3 anchor{0.0f}; // local space: where the stroke began
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
    };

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

    void beginStroke(EditorContext& editor, const GameObject& object, const SurfaceHit& hit, bool ctrl)
    {
        editor.history.endEdit();
        if (!object.hasComponent<EditableMeshComponent>())
        {
            // One undo step of its own, so undoing the first stroke does not also undo the conversion's name.
            geometry::PolyMesh mesh = geometry::subdivideToEdgeLength(
                geometry::generateShape(object.getComponent<ShapeComponent>()), kDetails[m_detail].edgeLength,
                kConversionFaces);
            editor.history.execute(std::make_unique<MakeEditableCommand>(editor.scene, editor.geometry, object.guid(),
                                                                         std::move(mesh)));
            editor.history.endEdit();
            m_noticeUntil = ImGui::GetTime() + kNoticeSeconds;
        }
        const glm::mat4 world = object.worldMatrix();
        Stroke stroke;
        stroke.object = object.guid();
        stroke.geometry = object.getComponent<EditableMeshComponent>().geometry;
        stroke.anchor = glm::vec3(glm::inverse(world) * glm::vec4(hit.point, 1.0f));
        stroke.normal = localNormal(world, hit.normal);
        m_stroke = stroke;
        const geometry::PolyMesh* mesh = editor.geometry.find(stroke.geometry);
        m_links.reset();
        if (mesh != nullptr)
        {
            m_links.emplace(*mesh);
        }
        step(editor, object, hit, ctrl);
    }

    void step(EditorContext& editor, const GameObject& object, const SurfaceHit& hit, bool ctrl)
    {
        const geometry::PolyMesh* mesh = editor.geometry.find(m_stroke->geometry);
        if (mesh == nullptr || !m_links || !m_links->matches(*mesh))
        {
            return;
        }
        const glm::mat4 world = object.worldMatrix();
        const float scale = (glm::length(glm::vec3(world[0])) + glm::length(glm::vec3(world[1])) +
                             glm::length(glm::vec3(world[2]))) /
                            3.0f;
        if (scale < 1.0e-6f)
        {
            return;
        }
        geometry::BrushSettings settings = m_settings;
        settings.radius /= scale;
        settings.strength /= scale;
        settings.invert = m_opposite != ctrl;
        const glm::vec3 centre(glm::inverse(world) * glm::vec4(hit.point, 1.0f));
        const float seconds = std::min(ImGui::GetIO().DeltaTime, kMaxStepSeconds);
        const std::vector<geometry::PointMove> moves =
            geometry::brushStep(*mesh, *m_links, settings, centre, m_stroke->anchor, m_stroke->normal, seconds);
        if (moves.empty())
        {
            return;
        }
        std::vector<PointEdit> edits;
        edits.reserve(moves.size());
        for (const geometry::PointMove& move : moves)
        {
            edits.push_back(PointEdit{.point = move.point, .before = mesh->positions[move.point], .after = move.position});
        }
        editor.history.execute(std::make_unique<EditGeometryCommand>(editor.geometry, m_stroke->geometry,
                                                                     std::move(edits), "Shape with Brush"));
    }

    void endStroke(EditorContext& editor)
    {
        if (m_stroke)
        {
            editor.history.endEdit();
            m_stroke.reset();
            m_links.reset();
        }
    }

    // A direction on the surface in world space, in the object's own space.
    static glm::vec3 localNormal(const glm::mat4& world, const glm::vec3& worldNormal)
    {
        const glm::vec3 local = glm::transpose(glm::mat3(world)) * worldNormal;
        const float length = glm::length(local);
        return length > 1.0e-8f ? local / length : glm::vec3(0.0f, 1.0f, 0.0f);
    }

    geometry::BrushSettings m_settings{.kind = geometry::BrushKind::Raise,
                                       .radius = 1.5f,
                                       .strength = 1.0f,
                                       .softness = 0.5f,
                                       .invert = false};
    bool m_opposite = false;
    std::size_t m_detail = 1;
    bool m_hasTarget = false;
    std::optional<SurfaceHit> m_hover;
    std::optional<Stroke> m_stroke;
    std::optional<geometry::MeshLinks> m_links;
    double m_noticeUntil = 0.0;
};

} // namespace

void registerBrushTool(ToolManager& tools)
{
    tools.add(std::make_unique<BrushTool>());
}

} // namespace rm::editor