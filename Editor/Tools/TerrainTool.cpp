// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/TerrainTool.cpp
//  Description: Implementation of the Terrain tool.
// =====================================================================================================================
#include "Editor/Tools/TerrainTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/TerrainCommands.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kMinRadius = 0.5f;
constexpr float kMaxRadius = 120.0f;
constexpr float kRadiusStep = 1.15f;
constexpr float kMaxStepSeconds = 0.05f; // a slow frame must not make a big jump
constexpr int kRingSegments = 64;
constexpr float kRingLift = 0.08f;       // metres above the ground, so the ring is not buried in it

using geometry::TerrainBrushKind;

struct ModeInfo
{
    TerrainBrushKind kind;
    const char* label;
    const char* tooltip;
};

constexpr std::array<ModeInfo, 5> kModes{{
    {TerrainBrushKind::Raise, "Raise", "Push the ground up where you drag. Hold Ctrl to dig down instead."},
    {TerrainBrushKind::Smooth, "Smooth", "Even out bumps and dents."},
    {TerrainBrushKind::Flatten, "Flatten", "Level the ground to one height. Ctrl+click picks the height."},
    {TerrainBrushKind::SetHeight, "Set Height", "Bring the ground to an exact height. Ctrl+click picks the height."},
    {TerrainBrushKind::Paint, "Paint", "Change which surface the ground shows."},
}};

class TerrainTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kTerrainToolId; }
    [[nodiscard]] const char* displayName() const override { return "Terrain"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Sculpt and paint the selected terrain: raise, smooth, flatten, set heights, paint surfaces (N).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return m_hasTarget ? "Drag on the terrain to sculpt. Ctrl does the opposite or picks a height. [ and ] change the size."
                           : "Click a terrain to select it. Make one with Create > Terrain.";
    }
    [[nodiscard]] char shortcut() const override { return 'N'; }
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
            m_radius = std::max(m_radius / kRadiusStep, kMinRadius);
        }
        if (input.rotateRightPressed)
        {
            m_radius = std::min(m_radius * kRadiusStep, kMaxRadius);
        }
        const Guid terrainId = object.getComponent<TerrainComponent>().terrain;
        const geometry::Heightfield* field = editor.terrains.find(terrainId);
        m_hover.reset();
        if (field != nullptr && input.ray)
        {
            m_hover = hoverOn(object, *field, *input.ray);
        }

        if (m_stroke)
        {
            if (!input.leftDown)
            {
                endStroke(editor);
            }
            else if (m_hover)
            {
                step(editor, object, terrainId);
            }
            return;
        }
        if (input.leftPressed && m_hover)
        {
            const bool picksHeight = input.ctrl && (m_kind == TerrainBrushKind::Flatten || m_kind == TerrainBrushKind::SetHeight);
            if (picksHeight)
            {
                m_height = m_hover->local.y;
                return;
            }
            editor.history.endEdit();
            if (m_kind == TerrainBrushKind::Flatten && m_levelFromClick)
            {
                m_height = m_hover->local.y;
            }
            m_stroke = Stroke{.object = object.guid(), .invert = input.ctrl};
            step(editor, object, terrainId);
        }
        if (m_stroke)
        {
            m_stroke->invert = input.ctrl;
        }
    }

    void drawOverlay(ToolContext& /*context*/, ViewportOverlay& overlay) override
    {
        if (!m_hover || !m_hasTarget)
        {
            return;
        }
        const Hover& hover = *m_hover;
        const auto ring = [&](float radius, float lift, OverlayColor color, bool followGround)
        {
            std::vector<glm::vec3> points;
            points.reserve(kRingSegments);
            for (int segment = 0; segment < kRingSegments; ++segment)
            {
                const float angle = glm::radians(360.0f * static_cast<float>(segment) / static_cast<float>(kRingSegments));
                const float x = hover.local.x + std::cos(angle) * radius;
                const float z = hover.local.z + std::sin(angle) * radius;
                const float y = followGround ? geometry::sampleHeight(*hover.field, x, z) + lift : lift;
                points.push_back(glm::vec3(hover.toWorld * glm::vec4(x, y, z, 1.0f)));
            }
            overlay.polyline(points, true, color);
        };
        const float localRadius = m_radius / hover.scale;
        ring(localRadius, kRingLift, OverlayColor::Accent, true);
        if (m_softness < 1.0f)
        {
            ring(localRadius * (1.0f - m_softness), kRingLift, OverlayColor::Muted, true);
        }
        if (m_kind == TerrainBrushKind::Flatten || m_kind == TerrainBrushKind::SetHeight)
        {
            ring(localRadius, m_height, OverlayColor::Preview, false); // the level the ground is brought to
        }
    }

    void drawSettings(EditorContext& editor) override
    {
        for (const ModeInfo& mode : kModes)
        {
            if (ImGui::RadioButton(mode.label, m_kind == mode.kind))
            {
                m_kind = mode.kind;
            }
            ImGui::SetItemTooltip("%s", mode.tooltip);
        }
        ImGui::SliderFloat("Size (m)", &m_radius, kMinRadius, kMaxRadius, "%.1f", ImGuiSliderFlags_Logarithmic);
        ui::helpTooltip("How wide the brush is. [ and ] change it in the Scene View.");
        if (m_kind == TerrainBrushKind::Paint)
        {
            drawLayerChoice(editor);
        }
        else
        {
            ImGui::SliderFloat("Strength", &m_strength, 0.1f, 20.0f, "%.1f", ImGuiSliderFlags_Logarithmic);
            ui::helpTooltip(m_kind == TerrainBrushKind::Raise
                                ? "How many metres per second the ground rises under the middle of the brush."
                                : "How fast the ground changes while you drag.");
        }
        ImGui::SliderFloat("Softness", &m_softness, 0.0f, 1.0f, "%.2f");
        ui::helpTooltip("0 changes everything inside the circle equally; 1 fades out from the centre.");
        if (m_kind == TerrainBrushKind::Flatten || m_kind == TerrainBrushKind::SetHeight)
        {
            ImGui::DragFloat("Height (m)", &m_height, 0.1f, -geometry::kMaxTerrainHeight, geometry::kMaxTerrainHeight, "%.2f");
            ui::helpTooltip("The height the ground is brought to, in metres above the terrain's own origin. "
                            "Ctrl+click in the Scene View picks the height under the pointer.");
        }
        if (m_kind == TerrainBrushKind::Flatten)
        {
            ImGui::Checkbox("Level to where I start", &m_levelFromClick);
            ui::helpTooltip("Use the height where the drag begins instead of the number above.");
        }
        if (!m_hasTarget)
        {
            ImGui::TextWrapped("Select a terrain in the Scene View or the Hierarchy first.");
        }
    }

private:
    struct Hover
    {
        const geometry::Heightfield* field = nullptr;
        glm::vec3 local{0.0f}; // in the terrain's space
        glm::mat4 toWorld{1.0f};
        float scale = 1.0f;
    };

    struct Stroke
    {
        Guid object;
        bool invert = false;
    };

    // The one selected terrain, otherwise an invalid object.
    static GameObject target(EditorContext& editor)
    {
        if (editor.selection.count() != 1 || editor.play.isPlaying())
        {
            return {};
        }
        GameObject object = editor.scene.findByGuid(editor.selection.object());
        return object.isValid() && object.hasComponent<TerrainComponent>() ? object : GameObject{};
    }

    static std::optional<Hover> hoverOn(const GameObject& object, const geometry::Heightfield& field, const Ray& ray)
    {
        const glm::mat4 world = object.worldMatrix();
        const glm::mat4 toLocal = glm::inverse(world);
        const glm::vec3 origin(toLocal * glm::vec4(ray.origin, 1.0f));
        const glm::vec3 direction(toLocal * glm::vec4(ray.direction, 0.0f));
        const std::optional<float> distance = geometry::raycastHeightfield(field, origin, direction);
        if (!distance)
        {
            return std::nullopt;
        }
        const float scale = (glm::length(glm::vec3(world[0])) + glm::length(glm::vec3(world[1])) +
                             glm::length(glm::vec3(world[2]))) /
                            3.0f;
        if (scale < 1.0e-6f)
        {
            return std::nullopt;
        }
        return Hover{.field = &field, .local = origin + direction * *distance, .toWorld = world, .scale = scale};
    }

    void step(EditorContext& editor, const GameObject& /*object*/, const Guid& terrainId)
    {
        if (!m_hover || !m_stroke)
        {
            return;
        }
        const geometry::Heightfield* field = editor.terrains.find(terrainId);
        if (field == nullptr)
        {
            return;
        }
        geometry::TerrainBrush brush;
        brush.kind = m_kind;
        brush.radius = m_radius / m_hover->scale;
        brush.strength = m_strength / m_hover->scale;
        brush.softness = m_softness;
        brush.invert = m_stroke->invert;
        brush.height = m_height;
        brush.layer = m_layer;
        const glm::vec2 centre(m_hover->local.x, m_hover->local.z);
        const geometry::PointRect rect = geometry::brushRect(*field, brush, centre);
        if (rect.empty())
        {
            return;
        }
        TerrainTile before = readTerrainTile(*field, rect);
        geometry::Heightfield* editable = editor.terrains.mutate(terrainId, rect);
        const float seconds = std::min(ImGui::GetIO().DeltaTime, kMaxStepSeconds);
        if (geometry::applyTerrainBrush(*editable, brush, centre, seconds).empty())
        {
            return;
        }
        TerrainTile after = readTerrainTile(*editable, rect);
        editor.history.execute(std::make_unique<EditTerrainCommand>(editor.terrains, terrainId, std::move(before),
                                                                    std::move(after), commandName(m_stroke->invert)));
    }

    [[nodiscard]] std::string commandName(bool invert) const
    {
        switch (m_kind)
        {
        case TerrainBrushKind::Raise:
            return invert ? "Lower Terrain" : "Raise Terrain";
        case TerrainBrushKind::Smooth:
            return "Smooth Terrain";
        case TerrainBrushKind::Flatten:
            return "Flatten Terrain";
        case TerrainBrushKind::SetHeight:
            return "Set Terrain Height";
        case TerrainBrushKind::Paint:
            return "Paint Terrain";
        }
        return "Edit Terrain";
    }

    void endStroke(EditorContext& editor)
    {
        if (m_stroke)
        {
            editor.history.endEdit();
            m_stroke.reset();
        }
    }

    // One button per layer, named after the material the terrain's object gives it.
    void drawLayerChoice(EditorContext& editor)
    {
        const GameObject object = target(editor);
        const SurfaceMaterialsComponent* materials = object.isValid() ? object.tryGetComponent<SurfaceMaterialsComponent>() : nullptr;
        for (uint8_t layer = 0; layer < geometry::kTerrainLayers; ++layer)
        {
            std::string label = std::format("Layer {}", layer + 1);
            if (materials != nullptr)
            {
                const Guid& material = materials->material(static_cast<geometry::SurfaceSlot>(layer));
                for (const StarterMaterial& starter : starterMaterials())
                {
                    if (starter.id == material)
                    {
                        label = std::format("Layer {}: {}", layer + 1, starter.name);
                    }
                }
            }
            if (ImGui::RadioButton(label.c_str(), m_layer == layer))
            {
                m_layer = layer;
            }
            ImGui::SetItemTooltip("Paint this surface. Choose its material in the Inspector, under Surface Materials.");
        }
    }

    TerrainBrushKind m_kind = TerrainBrushKind::Raise;
    float m_radius = 8.0f;
    float m_strength = 4.0f;
    float m_softness = 0.6f;
    float m_height = 0.0f;
    bool m_levelFromClick = true;
    uint8_t m_layer = 0;
    bool m_hasTarget = false;
    std::optional<Hover> m_hover;
    std::optional<Stroke> m_stroke;
};

} // namespace

void registerTerrainTool(ToolManager& tools)
{
    tools.add(std::make_unique<TerrainTool>());
}

} // namespace rm::editor