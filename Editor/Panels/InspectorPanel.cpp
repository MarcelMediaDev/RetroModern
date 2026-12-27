// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/InspectorPanel.cpp
//  Description: Implementation of the inspector panel.
// =====================================================================================================================

#include "Editor/Panels/InspectorPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Assets/AssetCatalog.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Inspector/InspectorRules.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
#include <string>

namespace rm::editor
{

namespace
{

// Runs one command per object, as one step when there are several.
void executeForAll(CommandHistory& history, std::vector<std::unique_ptr<ICommand>> commands, const std::string& name)
{
    if (commands.empty())
    {
        return;
    }
    if (commands.size() == 1)
    {
        history.execute(std::move(commands.front()));
        return;
    }
    history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
}

} // namespace

InspectorPanel::InspectorPanel(EditorContext& context)
    : m_context(context)
    , m_properties(context.history)
{
    addBuiltinDrawers(m_drawers);
}

const char* InspectorPanel::displayName() const
{
    return panel_names::kInspector;
}

void InspectorPanel::onImGui()
{
    const std::span<const Guid> selected = m_context.selection.objects();
    if (!std::ranges::equal(selected, m_inspected))
    {
        m_inspected.assign(selected.begin(), selected.end());
        m_properties.reset();
    }
    Scene& scene = m_context.activeScene();
    std::vector<GameObject> objects;
    for (const Guid& id : selected)
    {
        if (const GameObject object = scene.findByGuid(id); object.isValid())
        {
            objects.push_back(object);
        }
    }

    // The running copy is shown for inspection only; edits always go to the edited scene.
    const bool playing = m_context.play.isPlaying();
    if (playing)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
        ImGui::TextWrapped("Playing: these are the running game's values. Stop to edit the scene.");
        ImGui::PopStyleColor();
    }
    ImGui::BeginDisabled(playing);
    if (objects.empty())
    {
        drawEnvironment(scene);
    }
    else
    {
        drawObjects(objects);
    }
    ImGui::EndDisabled();
    m_properties.endFrame();
}

void InspectorPanel::drawObjects(std::span<GameObject> objects)
{
    if (objects.size() > 1)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
        ImGui::TextWrapped("%zu objects selected (active: %s). Showing the components they all have; a change "
                           "applies to all of them.",
                           objects.size(), objects.back().name().c_str());
        ImGui::PopStyleColor();
    }
    const bool anyPrefab = std::ranges::any_of(objects, [](const GameObject& object)
                                               { return object.hasComponent<PrefabInstanceComponent>(); });
    const bool anyFolder = std::ranges::any_of(objects, &GameObject::isFolder);
    const ComponentInfo* transform = m_context.components.findComponent<TransformComponent>();
    for (const ComponentInfo* component : sharedComponents(objects, m_context.components))
    {
        drawComponent(objects, *component, !component->sceneManaged && component != transform && !anyPrefab);
    }

    ImGui::Spacing();
    if (anyPrefab)
    {
        ImGui::TextColored(defaultTheme().colors.textMuted, "Prefab instances have the components of their prefab.");
    }
    else if (!anyFolder)
    {
        drawAddComponent(objects);
    }
}

void InspectorPanel::drawComponent(std::span<GameObject> objects, const ComponentInfo& component, bool canRemove)
{
    const TypeInfo& type = component.type;
    ImGui::PushID(type.name.c_str());
    const bool open = ImGui::CollapsingHeader(type.displayName.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
    if (ImGui::BeginItemTooltip())
    {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextUnformatted(type.description.c_str());
        if (!type.docLink.empty())
        {
            ImGui::TextColored(defaultTheme().colors.textMuted, "More in %s", type.docLink.c_str());
        }
        if (canRemove)
        {
            ImGui::TextColored(defaultTheme().colors.textMuted, "Right-click to remove it.");
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    bool removed = false;
    if (canRemove && ImGui::BeginPopupContextItem("component menu"))
    {
        if (ImGui::MenuItem("Remove Component"))
        {
            std::vector<std::unique_ptr<ICommand>> commands;
            for (const GameObject& object : objects)
            {
                commands.push_back(std::make_unique<ComponentCommand>(
                    m_context.scene, m_context.components, object.guid(), type.name, ComponentCommand::Action::Remove));
            }
            executeForAll(m_context.history, std::move(commands),
                          std::format("Remove {} from {} Objects", type.displayName, objects.size()));
            m_properties.reset();
            removed = true;
        }
        ImGui::EndPopup();
    }

    if (open && !removed)
    {
        std::vector<void*> targets;
        for (GameObject& object : objects)
        {
            targets.push_back(component.get(object));
        }
        const PropertyEditor::MakeCommand makeCommand = [&](std::size_t index, PropertyChange change)
        {
            return std::make_unique<SetPropertiesCommand>(m_context.scene, m_context.components, objects[index].guid(),
                                                          type.name, std::vector{std::move(change)});
        };
        const auto drawProperty = [&](const PropertyInfo& property)
        { m_properties.draw(type, property, targets, makeCommand, type.name + "." + property.name); };
        const auto drawResourceProperty = [&](const PropertyInfo& property, ResourceKind kind)
        {
            const std::vector<ResourceChoice> choices = resourceChoices(kind, m_context.assets, m_context.resources);
            m_properties.drawChoice(
                type, property, targets, makeCommand, choices, [&](const Guid& id)
                { return resourceName(id, kind, choices, m_context.resources); }, payloadType(kind));
        };
        if (PropertyEditor::beginRows("properties"))
        {
            if (const ComponentDrawer* drawer = m_drawers.find(type.name))
            {
                (*drawer)(ComponentDrawContext{.editor = m_context,
                                               .component = component,
                                               .objects = objects,
                                               .drawProperty = drawProperty,
                                               .drawResourceProperty = drawResourceProperty});
            }
            else
            {
                for (const PropertyInfo& property : type.properties)
                {
                    drawProperty(property);
                }
            }
            PropertyEditor::endRows();
        }
        m_properties.drawRefusal(type);
    }
    ImGui::PopID();
}

void InspectorPanel::drawAddComponent(std::span<GameObject> objects)
{
    if (ImGui::Button("Add Component", ImVec2(-FLT_MIN, 0.0f)))
    {
        ImGui::OpenPopup("add component");
    }
    ImGui::SetItemTooltip(objects.size() == 1 ? "Give this object another component, such as a light or a camera."
                                              : "Give every selected object that lacks it another component.");
    if (!ImGui::BeginPopup("add component"))
    {
        return;
    }
    const ComponentInfo* transform = m_context.components.findComponent<TransformComponent>();
    bool any = false;
    for (const ComponentInfo* component : m_context.components.components())
    {
        const auto lacking = [component](const GameObject& object) { return !component->has(object); };
        if (component->sceneManaged || component == transform || std::ranges::none_of(objects, lacking))
        {
            continue;
        }
        any = true;
        if (ImGui::Selectable(component->type.displayName.c_str()))
        {
            std::vector<std::unique_ptr<ICommand>> commands;
            for (const GameObject& object : objects | std::views::filter(lacking))
            {
                commands.push_back(std::make_unique<ComponentCommand>(m_context.scene, m_context.components,
                                                                      object.guid(), component->type.name,
                                                                      ComponentCommand::Action::Add));
            }
            std::string name = std::format("Add {} to {} Objects", component->type.displayName, commands.size());
            executeForAll(m_context.history, std::move(commands), name);
        }
        ImGui::SetItemTooltip("%s", component->type.description.c_str());
    }
    if (!any)
    {
        ImGui::TextDisabled(objects.size() == 1 ? "This object has every component."
                                                : "The selected objects have every component.");
    }
    ImGui::EndPopup();
}

void InspectorPanel::drawEnvironment(Scene& scene)
{
    ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
    ImGui::TextWrapped("Nothing is selected: this is the scene's environment. Select an object in the hierarchy or "
                       "the viewport to see and change its components.");
    ImGui::PopStyleColor();
    ImGui::Spacing();

    SceneEnvironment& environment = scene.environment();
    const auto& current = environment.renderPreset;
    const auto inherited = m_context.projectRenderPreset.empty() ? std::string("Inherit")
                                                                : "Inherit - " + m_context.projectRenderPreset;
    if (ImGui::BeginCombo("Game preset", current.empty() ? inherited.c_str() : current.c_str()))
    {
        const auto option = [&](std::string_view name, const char* description)
        {
            const bool selected = name == current;
            if (ImGui::Selectable(name.empty() ? inherited.c_str() : name.data(), selected) && !selected)
            {
                SceneEnvironment after = environment;
                after.renderPreset = name;
                m_context.history.endEdit();
                m_context.history.execute(std::make_unique<SetEnvironmentCommand>(
                    m_context.scene, environment, std::move(after), "Change Game Preset"));
                m_context.history.endEdit();
            }
            ImGui::SetItemTooltip("%s", description);
            if (selected)
            {
                ImGui::SetItemDefaultFocus();
            }
        };
        option({}, "Use the project default when set. Otherwise follow the viewport or player.");
        for (const auto& preset : renderPresets())
        {
            option(preset.name, preset.description.data());
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Save this scene's look for Game View and the standalone player.");
    if (!current.empty() && !findRenderPreset(current))
    {
        ImGui::TextWrapped("Preset unavailable. This scene inherits the default look.");
    }
    ImGui::Spacing();
    const auto section =
        [&]<typename Settings>(std::optional<Settings> SceneEnvironment::* member, const char* offTooltip)
    {
        const TypeInfo* type = m_context.components.findType<Settings>();
        if (type == nullptr)
        {
            return;
        }
        ImGui::PushID(type->name.c_str());
        std::optional<Settings>& settings = environment.*member;
        bool enabled = settings.has_value();
        if (ImGui::Checkbox("##enabled", &enabled))
        {
            SceneEnvironment after = environment;
            after.*member = enabled ? std::optional<Settings>(Settings{}) : std::nullopt;
            m_context.history.endEdit();
            m_context.history.execute(std::make_unique<SetEnvironmentCommand>(
                m_context.scene, environment, std::move(after),
                std::format("Turn {} {}", type->displayName, enabled ? "On" : "Off")));
            m_context.history.endEdit();
        }
        ImGui::SetItemTooltip("%s", enabled ? "Switch it off." : offTooltip);
        ImGui::SameLine();
        const bool open = ImGui::CollapsingHeader(type->displayName.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
        ImGui::SetItemTooltip("%s", type->description.c_str());
        if (open && settings && PropertyEditor::beginRows("properties"))
        {
            void* target = &*settings;
            const PropertyEditor::MakeCommand makeCommand = [&](std::size_t, PropertyChange change)
            {
                SceneEnvironment after = environment;
                type->findProperty(change.property)->set(&*(after.*member), change.after);
                return std::make_unique<SetEnvironmentCommand>(m_context.scene, environment, std::move(after),
                                                               "Change " + type->displayName);
            };
            for (const PropertyInfo& property : type->properties)
            {
                m_properties.draw(*type, property, std::span(&target, 1), makeCommand,
                                  type->name + "." + property.name);
            }
            PropertyEditor::endRows();
        }
        if (open && settings)
        {
            m_properties.drawRefusal(*type);
        }
        ImGui::PopID();
    };
    section(&SceneEnvironment::sky, "The scene has no sky: a plain background and a neutral light. Switch it on.");
    section(&SceneEnvironment::fog, "The scene has no fog. Switch it on.");
}

} // namespace rm::editor
