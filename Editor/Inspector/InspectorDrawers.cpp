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
#include "Editor/Commands/GeometryCommands.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Commands/TerrainCommands.h"
#include "Editor/Inspector/InspectorRules.h"
#include "Editor/Inspector/PropertyEditor.h"
#include "Editor/Inspector/ScriptDrawer.h"
#include "Editor/Tools/PathTool.h"
#include "Editor/Tools/TerrainTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Gizmo.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/HeightmapIO.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace rm::editor
{

namespace
{

// What black and white mean in a heightmap, remembered while the editor runs.
struct HeightmapRange
{
    float low = 0.0f;
    float high = 40.0f;
};
HeightmapRange g_heightmapRange;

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

// Runs `action` as one undo step named `name` for every inspected object that `applies` to.
template <typename Applies, typename MakeCommand>
void runForObjects(const ComponentDrawContext& context, std::string_view single, std::string_view many, Applies applies,
                   MakeCommand makeCommand)
{
    EditorContext& editor = context.editor;
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const GameObject& object : context.objects)
    {
        if (applies(object))
        {
            commands.push_back(makeCommand(object));
        }
    }
    if (commands.empty())
    {
        return;
    }
    const std::string name =
        commands.size() == 1 ? std::string(single) : std::format("{} ({} objects)", many, commands.size());
    editor.history.endEdit();
    editor.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
    editor.history.endEdit();
}

// Sets the size of every inspected plain shape that `resize` gives a new size, as one undo step that keeps growing
// while the widget drawn last is held.
template <typename Resize>
void resizeShapes(const ComponentDrawContext& context, const char* name, Resize resize)
{
    EditorContext& editor = context.editor;
    if (ImGui::IsItemActivated())
    {
        editor.history.endEdit();
    }
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const GameObject& object : context.objects)
    {
        if (object.hasComponent<EditableMeshComponent>())
        {
            continue;
        }
        const ShapeComponent& shape = object.getComponent<ShapeComponent>();
        const std::optional<glm::vec3> size = resize(shape);
        if (size && *size != shape.size)
        {
            commands.push_back(
                std::make_unique<SetPropertiesCommand>(editor.scene, editor.components, object.guid(), "Shape",
                                                       std::vector{PropertyChange{"size", shape.size, *size}}));
        }
    }
    if (!commands.empty())
    {
        editor.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
    }
}

// The slope of ramps and stairs in degrees. It is not stored: changing it changes the height, keeping the length.
void drawSlope(const ComponentDrawContext& context)
{
    const auto sloped = [](const GameObject& object)
    {
        return geometry::hasSlope(object.getComponent<ShapeComponent>().kind) &&
               !object.hasComponent<EditableMeshComponent>();
    };
    const auto active = std::ranges::find_if(context.objects.rbegin(), context.objects.rend(), sloped);
    if (active == context.objects.rend())
    {
        return;
    }
    PropertyEditor::beginRow("Slope",
                             "How steep it climbs, in degrees. Changing it changes the height; the length stays.");
    float degrees = geometry::slopeDegrees(active->getComponent<ShapeComponent>().size);
    const bool changed =
        ImGui::DragFloat("##slope", &degrees, 0.25f, 1.0f, 80.0f, "%.1f degrees", ImGuiSliderFlags_AlwaysClamp);
    const bool released = ImGui::IsItemDeactivated();
    if (changed)
    {
        resizeShapes(context, "Change Slope",
                     [degrees](const ShapeComponent& shape) -> std::optional<glm::vec3>
                     {
                         if (!geometry::hasSlope(shape.kind))
                         {
                             return std::nullopt;
                         }
                         return glm::vec3(shape.size.x, geometry::heightForSlope(shape.size.z, degrees), shape.size.z);
                     });
    }
    if (released)
    {
        context.editor.history.endEdit();
    }
}

struct DetailLevel
{
    const char* label;
    float faceSize;
};
constexpr std::array<DetailLevel, 3> kDetailLevels{{{"Low", 2.0f}, {"Medium", 1.0f}, {"High", 0.5f}}};

// Detail as Low / Medium / High; the exact face size is under More settings.
void drawDetailLevel(const ComponentDrawContext& context, const PropertyInfo& property)
{
    const float faceSize = context.objects.back().getComponent<ShapeComponent>().detail;
    const auto level = std::ranges::find(kDetailLevels, faceSize, &DetailLevel::faceSize);
    const std::string preview =
        level != kDetailLevels.end() ? std::string(level->label) : std::format("Custom ({:g} m faces)", faceSize);
    PropertyEditor::beginRow("Detail", "How finely the top is cut into faces. More detail can be shaped more finely "
                                       "but makes the shape heavier.");
    if (!ImGui::BeginCombo("##detailLevel", preview.c_str()))
    {
        return;
    }
    for (const DetailLevel& choice : kDetailLevels)
    {
        if (ImGui::Selectable(std::format("{} ({:g} m faces)", choice.label, choice.faceSize).c_str(),
                              level != kDetailLevels.end() && level->faceSize == choice.faceSize))
        {
            EditorContext& editor = context.editor;
            runForObjects(
                context, "Change Detail", "Change Detail",
                [&property](const GameObject& object)
                {
                    const auto& shape = object.getComponent<ShapeComponent>();
                    return shapePropertyApplies(property.name, shape.kind, shape.opening);
                },
                [&editor, &choice](const GameObject& object) -> std::unique_ptr<ICommand>
                {
                    return std::make_unique<SetPropertiesCommand>(
                        editor.scene, editor.components, object.guid(), "Shape",
                        std::vector{
                            PropertyChange{"detail", object.getComponent<ShapeComponent>().detail, choice.faceSize}});
                });
        }
    }
    ImGui::EndCombo();
}

void drawShape(const ComponentDrawContext& context)
{
    // A setting is shown when it does something for at least one of the selected shapes.
    std::vector<const PropertyInfo*> more;
    for (const PropertyInfo& property : context.component.type.properties)
    {
        const bool applies =
            std::ranges::any_of(context.objects,
                                [&property](const GameObject& object)
                                {
                                    const auto& shape = object.getComponent<ShapeComponent>();
                                    return shapePropertyApplies(property.name, shape.kind, shape.opening);
                                });
        if (!applies)
        {
            continue;
        }
        if (property.name == "detail")
        {
            drawDetailLevel(context, property);
            more.push_back(&property);
            continue;
        }
        context.drawProperty(property);
        if (property.name == "size")
        {
            drawSlope(context);
        }
    }
    if (!more.empty())
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        if (ui::moreSettings(context.editor.guidance.moreSettingsOpen))
        {
            for (const PropertyInfo* property : more)
            {
                context.drawProperty(*property);
            }
        }
    }
    const bool anyEditable = std::ranges::any_of(context.objects, [](const GameObject& object)
                                                 { return object.hasComponent<EditableMeshComponent>(); });
    const bool anyShape = std::ranges::any_of(context.objects, [](const GameObject& object)
                                              { return !object.hasComponent<EditableMeshComponent>(); });
    PropertyEditor::beginRow("Edit", "");
    if (anyShape)
    {
        if (ImGui::Button("Make Editable", ImVec2(-FLT_MIN, 0.0f)))
        {
            EditorContext& editor = context.editor;
            runForObjects(
                context, "Make Shape Editable", "Make Shapes Editable",
                [](const GameObject& object) { return !object.hasComponent<EditableMeshComponent>(); },
                [&editor](const GameObject& object) -> std::unique_ptr<ICommand>
                { return std::make_unique<MakeEditableCommand>(editor.scene, editor.geometry, object.guid()); });
        }
        ImGui::SetItemTooltip("Turn the shape into faces and corners that the Face tools can change. Changing the "
                              "size afterwards no longer reshapes it. Undo and Reset to Shape bring the shape back.");
    }
    else if (anyEditable)
    {
        ImGui::TextDisabled("Already editable");
    }
}

// Shows the surfaces the active shape has, under the names its kind gives them (a ramp has a slope, a wall an opening).
void drawSurfaceMaterials(const ComponentDrawContext& context)
{
    const GameObject& active = context.objects.back();
    const auto* shape = active.tryGetComponent<ShapeComponent>();
    const geometry::ShapeInfo* info = shape != nullptr ? &geometry::shapeInfo(shape->kind) : nullptr;
    const bool isTerrain = active.hasComponent<TerrainComponent>(); // its four layers use the four slots
    const auto* path = active.tryGetComponent<PathComponent>();
    constexpr std::array<std::string_view, geometry::kSurfaceSlotCount> kSlotProperties{"top", "sides", "bottom",
                                                                                        "trim"};
    for (const PropertyInfo& property : context.component.type.properties)
    {
        const auto slot = std::ranges::find(kSlotProperties, property.name);
        if (slot == kSlotProperties.end())
        {
            context.drawProperty(property);
            continue;
        }
        const auto slotIndex = static_cast<std::size_t>(slot - kSlotProperties.begin());
        const std::string layerName = std::format("Layer {}", slotIndex + 1);
        const char* name = property.displayName.c_str();
        if (isTerrain)
        {
            name = layerName.c_str();
        }
        else if (path != nullptr)
        {
            name = geometry::pathProfileInfo(path->profile).slotNames[slotIndex];
        }
        else if (info != nullptr)
        {
            name = info->slotNames[slotIndex];
        }
        if (name == nullptr)
        {
            continue;
        }
        PropertyInfo labelled = property;
        labelled.displayName = name;
        context.drawResourceProperty(labelled, ResourceKind::Material);
    }
}

void drawEditableMesh(const ComponentDrawContext& context)
{
    const GameObject& active = context.objects.back();
    if (const geometry::PolyMesh* mesh =
            context.editor.geometry.find(active.getComponent<EditableMeshComponent>().geometry);
        mesh != nullptr)
    {
        PropertyEditor::beginRow(
            "Faces", "How many faces and corners this shape has. An editable shape can have up to 20,000 faces.");
        ImGui::Text("%zu faces, %zu corners", mesh->faceCount(), mesh->positions.size());
    }
    else
    {
        PropertyEditor::beginRow("Faces", "");
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.3f, 1.0f), "Missing from the project");
        ImGui::SetItemTooltip(
            "The .rmgeo file with this shape's edits was not found. The object shows its original shape instead.");
    }
    PropertyEditor::beginRow("Reset", "");
    const bool canReset = active.hasComponent<ShapeComponent>();
    ImGui::BeginDisabled(!canReset);
    if (ImGui::Button("Reset to Shape", ImVec2(-FLT_MIN, 0.0f)))
    {
        EditorContext& editor = context.editor;
        runForObjects(
            context, "Reset to Shape", "Reset to Shape", [](const GameObject&) { return true; },
            [&editor](const GameObject& object) -> std::unique_ptr<ICommand>
            { return std::make_unique<ResetToShapeCommand>(editor.scene, object.guid()); });
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip(canReset ? "Throw the edits away and show the shape again. Undo brings the edits back."
                                   : "This object has no shape to go back to.");
}
void importHeightmap(EditorContext& editor, const Guid& object, const std::filesystem::path& file)
{
    const GameObject target = editor.scene.findByGuid(object);
    const auto* terrain = target.isValid() ? target.tryGetComponent<TerrainComponent>() : nullptr;
    const geometry::Heightfield* current = terrain != nullptr ? editor.terrains.find(terrain->terrain) : nullptr;
    if (current == nullptr)
    {
        return;
    }
    const Result<HeightmapSamples> samples = loadHeightmap(file);
    if (!samples)
    {
        RM_LOG_ERROR("Editor", "Could not import the height image: {}", samples.error().message);
        return;
    }
    // The terrain keeps its size on the ground; the image decides how many points it has.
    const float spacing = current->sizeMetres() / static_cast<float>(samples->side - 1);
    if (spacing > geometry::kMaxTerrainSpacing)
    {
        RM_LOG_ERROR("Editor", "Could not import the height image: it would spread its points more than {} m apart",
                     geometry::kMaxTerrainSpacing);
        return;
    }
    geometry::Heightfield imported = geometry::heightfieldFromSamples(samples->values, samples->side, spacing,
                                                                      g_heightmapRange.low, g_heightmapRange.high);
    geometry::copyLayers(imported, *current);
    if (const Result<void> valid = geometry::validateHeightfield(imported); !valid)
    {
        RM_LOG_ERROR("Editor", "Could not import the height image: {}", valid.error().message);
        return;
    }
    editor.history.endEdit();
    editor.history.execute(std::make_unique<ReplaceTerrainCommand>(editor.terrains, terrain->terrain, *current,
                                                                   std::move(imported), "Import Height Image"));
    editor.history.endEdit();
    RM_LOG_INFO("Editor", "Imported the height image {} ({} x {} points, {} m to {} m)", pathToUtf8(file),
                samples->side, samples->side, g_heightmapRange.low, g_heightmapRange.high);
}

// Writes the terrain's heights, as a PNG for looking at and as RAW16 for other tools, into <project>/Exports.
void exportHeightmap(EditorContext& editor, const GameObject& object, const geometry::Heightfield& field)
{
    if (editor.projectRoot.empty())
    {
        RM_LOG_ERROR("Editor", "Open a project before exporting a height image");
        return;
    }
    const auto [lowest, highest] = std::ranges::minmax_element(field.heights);
    const float low = *lowest;
    const float high = std::max(*highest, low + 1.0f);
    HeightmapSamples samples{.side = field.points(), .values = geometry::samplesFromHeightfield(field, low, high)};
    const std::string name = std::format("Terrain-{}", object.guid().toString().substr(0, 8));
    const std::filesystem::path folder = editor.projectRoot / "Exports";
    const Result<void> png = saveHeightmapPng(folder / pathFromUtf8(name + ".png"), samples);
    const Result<void> raw = saveHeightmapRaw(folder / pathFromUtf8(name + ".raw"), samples);
    if (!png || !raw)
    {
        RM_LOG_ERROR("Editor", "Could not export the height image: {}", (!png ? png : raw).error().message);
        return;
    }
    RM_LOG_INFO("Editor",
                "Exported {} .png and .raw to {}. The range is {:.2f} m (black) to {:.2f} m (white); enter it "
                "when you import the height image again.",
                name, pathToUtf8(folder), low, high);
}

// Shows the settings the path's profile uses: a fence has no width, a road no height.
void drawPath(const ComponentDrawContext& context)
{
    EditorContext& editor = context.editor;
    const geometry::PathProfile profile = context.objects.back().getComponent<PathComponent>().profile;
    for (const PropertyInfo& property : context.component.type.properties)
    {
        const bool hidden = (property.name == "width" && profile == geometry::PathProfile::Fence) ||
                            (property.name == "height" && profile == geometry::PathProfile::Road) ||
                            (property.name == "postSpacing" && profile != geometry::PathProfile::Fence);
        if (!hidden)
        {
            context.drawProperty(property);
        }
    }
    PropertyEditor::beginRow("Points",
                             "The path goes through its child objects in the order they are in the Hierarchy.");
    ImGui::TextDisabled("%zu child objects", context.objects.back().children().size());
    PropertyEditor::beginRow("Edit", "");
    if (ImGui::Button("Edit Points", ImVec2(-FLT_MIN, 0.0f)))
    {
        editor.tools.setActive(kPathToolId, editor);
    }
    ImGui::SetItemTooltip("Switch to the Path tool (P) to add, move, insert and delete points in the Scene View.");
}

void drawTerrain(const ComponentDrawContext& context)
{
    EditorContext& editor = context.editor;
    const GameObject& active = context.objects.back();
    const Guid terrainId = active.getComponent<TerrainComponent>().terrain;
    const geometry::Heightfield* field = editor.terrains.find(terrainId);
    if (field == nullptr)
    {
        PropertyEditor::beginRow("Terrain", "");
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.3f, 1.0f), "Missing from the project");
        ImGui::SetItemTooltip("The .rmterrain file of this terrain was not found, so nothing is drawn.");
        return;
    }
    PropertyEditor::beginRow("Size",
                             "How big the terrain is and how many points it has. Terrains have up to 512 x 512 cells.");
    ImGui::Text("%.0f m square, %u x %u cells", field->sizeMetres(), field->cells, field->cells);

    PropertyEditor::beginRow(
        "Detail", "The distance between the points of the ground. Smaller means finer shapes but a heavier terrain.");
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##detail", std::format("{:g} m between points", field->spacing).c_str()))
    {
        for (const float spacing : {0.5f, 1.0f, 2.0f, 4.0f})
        {
            const auto cells = static_cast<uint32_t>(std::lround(field->sizeMetres() / spacing));
            const bool possible = cells >= 4 && cells <= geometry::kMaxTerrainCells;
            ImGui::BeginDisabled(!possible);
            if (ImGui::Selectable(std::format("{:g} m between points", spacing).c_str(), spacing == field->spacing) &&
                possible)
            {
                editor.history.endEdit();
                editor.history.execute(std::make_unique<ReplaceTerrainCommand>(
                    editor.terrains, terrainId, *field, geometry::resampleHeightfield(*field, cells),
                    "Change Terrain Detail"));
                editor.history.endEdit();
            }
            ImGui::EndDisabled();
        }
        ImGui::EndCombo();
    }

    PropertyEditor::beginRow("Sculpt", "");
    if (ImGui::Button("Sculpt Terrain", ImVec2(-FLT_MIN, 0.0f)))
    {
        editor.tools.setActive(kTerrainToolId, editor);
    }
    ImGui::SetItemTooltip("Switch to the Terrain tool (N) to raise, smooth, flatten and paint the ground.");

    PropertyEditor::beginRow("Reset", "");
    if (ImGui::Button("Reset to Flat", ImVec2(-FLT_MIN, 0.0f)))
    {
        geometry::Heightfield flat = geometry::makeFlatHeightfield(field->cells, field->spacing);
        editor.history.endEdit();
        editor.history.execute(std::make_unique<ReplaceTerrainCommand>(editor.terrains, terrainId, *field,
                                                                       std::move(flat), "Reset Terrain to Flat"));
        editor.history.endEdit();
    }
    ImGui::SetItemTooltip("Level the whole terrain at height 0 and paint it with Layer 1. Undo brings it back.");

    PropertyEditor::beginRow("Height image", "A greyscale picture of the heights, for terrain made in other programs.");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::DragFloatRange2("##range", &g_heightmapRange.low, &g_heightmapRange.high, 0.5f, -geometry::kMaxTerrainHeight,
                           geometry::kMaxTerrainHeight, "Black: %.1f m", "White: %.1f m");
    ImGui::SetItemTooltip(
        "The heights that black and white stand for when importing. Exporting writes its own range to the Console.");
    PropertyEditor::beginRow("", "");
    const float halfWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    ImGui::BeginDisabled(editor.platform == nullptr);
    if (ImGui::Button("Import...", ImVec2(halfWidth, 0.0f)))
    {
        const Guid object = active.guid();
        editor.platform->showOpenFileDialog("Height image (PNG or RAW16)", "png;raw;r16",
                                            [&editor, object](const std::filesystem::path& file)
                                            { importHeightmap(editor, object, file); });
    }
    ImGui::SetItemTooltip(
        "Replace the heights with a square PNG (8 or 16 bit) or RAW16 file of 3 to 513 samples a side. "
        "The terrain keeps its size and its painted layers.");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Export", ImVec2(-FLT_MIN, 0.0f)))
    {
        exportHeightmap(editor, active, *field);
    }
    ImGui::SetItemTooltip("Write the heights as an 8-bit PNG and a 16-bit RAW file in the project's Exports folder.");
}

// Mass only matters to moving bodies.
void drawRigidBody(const ComponentDrawContext& context)
{
    const bool anyMoving =
        std::ranges::any_of(context.objects, [](const GameObject& object)
                            { return object.getComponent<RigidBodyComponent>().motion == BodyMotion::Moving; });
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (property.name != "mass" || anyMoving)
        {
            context.drawProperty(property);
        }
    }
}

bool colliderPropertyApplies(std::string_view property, ColliderShape shape)
{
    if (property == "isTrigger")
    {
        return true;
    }
    if (shape == ColliderShape::Mesh)
    {
        return property == "shape";
    }
    if (property == "size")
    {
        return shape == ColliderShape::Box;
    }
    if (property == "radius")
    {
        return shape != ColliderShape::Box;
    }
    if (property == "height")
    {
        return shape == ColliderShape::Capsule;
    }
    return true;
}

// Mesh colliders take their size from the meshes themselves.
bool fittable(const GameObject& object)
{
    return object.getComponent<ColliderComponent>().shape != ColliderShape::Mesh;
}

// Sizes and centres every inspected collider on the box around what its object draws.
void fitColliders(const ComponentDrawContext& context)
{
    EditorContext& editor = context.editor;
    runForObjects(
        context, "Fit Collider", "Fit Colliders", [&editor](const GameObject& object)
        { return fittable(object) && drawnGeometry(object, editor.resources).bounds().has_value(); },
        [&editor](const GameObject& object) -> std::unique_ptr<ICommand>
        {
            const LocalBox box = *drawnGeometry(object, editor.resources).bounds();
            const ColliderComponent& before = object.getComponent<ColliderComponent>();
            const glm::vec3 size = glm::max(box.max - box.min, glm::vec3(0.01f));
            const float across = std::max(size.x, size.z) * 0.5f;
            return std::make_unique<SetPropertiesCommand>(
                editor.scene, editor.components, object.guid(), "Collider",
                std::vector{PropertyChange{"size", before.size, size},
                            PropertyChange{"radius", before.radius,
                                           before.shape == ColliderShape::Sphere
                                               ? std::max({size.x, size.y, size.z}) * 0.5f
                                               : across},
                            PropertyChange{"height", before.height, std::max(size.y, across * 2.0f)},
                            PropertyChange{"offset", before.offset, (box.min + box.max) * 0.5f}});
        });
}

void drawCollider(const ComponentDrawContext& context)
{
    for (const PropertyInfo& property : context.component.type.properties)
    {
        const bool applies = std::ranges::any_of(
            context.objects, [&property](const GameObject& object)
            { return colliderPropertyApplies(property.name, object.getComponent<ColliderComponent>().shape); });
        if (applies)
        {
            context.drawProperty(property);
        }
    }
    if (std::ranges::none_of(context.objects, fittable))
    {
        return;
    }
    PropertyEditor::beginRow("Fit", "");
    if (ImGui::Button("Fit to Object", ImVec2(-FLT_MIN, 0.0f)))
    {
        fitColliders(context);
    }
    ImGui::SetItemTooltip("Size and centre the collider on the box around what the object draws.");
}

// The distances only matter to 3D sounds.
void drawAudioSource(const ComponentDrawContext& context)
{
    const bool anySpatial = std::ranges::any_of(context.objects, [](const GameObject& object)
                                                { return object.getComponent<AudioSourceComponent>().spatial; });
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (property.name == "sound")
        {
            context.drawResourceProperty(property, ResourceKind::Sound);
        }
        else if (anySpatial || (property.name != "minDistance" && property.name != "maxDistance"))
        {
            context.drawProperty(property);
        }
    }
}

// A rectangle that fills its parent has no placement to edit.
void drawUiRect(const ComponentDrawContext& context)
{
    const bool allStretch = std::ranges::all_of(context.objects, [](const GameObject& object)
                                                { return object.getComponent<UiRectComponent>().stretch; });
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (!allStretch || property.name == "stretch")
        {
            context.drawProperty(property);
        }
    }
}

void drawUiText(const ComponentDrawContext& context)
{
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (property.name == "font")
        {
            context.drawResourceProperty(property, ResourceKind::Font);
        }
        else
        {
            context.drawProperty(property);
        }
    }
}

void drawUiImage(const ComponentDrawContext& context)
{
    for (const PropertyInfo& property : context.component.type.properties)
    {
        if (property.name == "texture")
        {
            context.drawResourceProperty(property, ResourceKind::Texture);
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
    drawers.add("Shape", drawShape);
    drawers.add("SurfaceMaterials", drawSurfaceMaterials);
    drawers.add("EditableMesh", drawEditableMesh);
    drawers.add("Terrain", drawTerrain);
    drawers.add("Path", drawPath);
    drawers.add("RigidBody", drawRigidBody);
    drawers.add("Collider", drawCollider);
    drawers.add("AudioSource", drawAudioSource);
    drawers.add("Script", drawScript);
    drawers.add("UiRect", drawUiRect);
    drawers.add("UiText", drawUiText);
    drawers.add("UiImage", drawUiImage);
}

} // namespace rm::editor
