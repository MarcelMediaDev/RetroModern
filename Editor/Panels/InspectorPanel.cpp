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
#include "Editor/Commands/SceneCommands.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"

#include <glm/geometric.hpp>
#include <glm/gtc/color_space.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <climits>
#include <cmath>
#include <memory>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kDragSpeed = 0.01f;
constexpr float kDegreesDragSpeed = 0.5f;
constexpr std::size_t kMaxTextLength = 256;
// Cached Euler angles are kept while they still give the object's rotation (|dot| of the quaternions near 1).
constexpr float kSameRotation = 1.0f - 1e-5f;

struct FloatLimits
{
    float minimum = -FLT_MAX;
    float maximum = FLT_MAX;
    ImGuiSliderFlags flags = ImGuiSliderFlags_None;
};

FloatLimits floatLimits(const PropertyInfo& property)
{
    FloatLimits limits;
    if (property.minimum || property.maximum)
    {
        limits.minimum = property.minimum.value_or(-FLT_MAX);
        limits.maximum = property.maximum.value_or(FLT_MAX);
        limits.flags = ImGuiSliderFlags_AlwaysClamp;
    }
    return limits;
}

} // namespace

InspectorPanel::InspectorPanel(EditorContext& context)
    : m_context(context)
{
}

const char* InspectorPanel::displayName() const
{
    return panel_names::kInspector;
}

void InspectorPanel::onImGui()
{
    const Guid selected = m_context.selection.object();
    if (selected != m_object)
    {
        m_object = selected;
        m_eulerDegrees.clear();
        m_error.clear();
        m_errorComponent.clear();
    }
    GameObject object = selected.isValid() ? m_context.activeScene().findByGuid(selected) : GameObject();
    if (!object.isValid())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
        ImGui::TextWrapped("Select an object in the hierarchy or the viewport to see and change its components.");
        ImGui::PopStyleColor();
        return;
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
    drawObject(object);
    ImGui::EndDisabled();

    // A continuous edit (a drag, typing into a field) ends when the user lets go of the widget.
    if (m_editing && !ImGui::IsAnyItemActive())
    {
        m_context.history.endEdit();
        m_editing = false;
    }
}

void InspectorPanel::drawObject(GameObject& object)
{
    const bool prefabInstance = object.hasComponent<PrefabInstanceComponent>();
    const ComponentInfo* transform = m_context.components.findComponent<TransformComponent>();
    for (const ComponentInfo* component : m_context.components.components())
    {
        if (component->has(object))
        {
            drawComponent(object, *component, !component->sceneManaged && component != transform && !prefabInstance);
        }
    }

    ImGui::Spacing();
    if (prefabInstance)
    {
        ImGui::TextColored(defaultTheme().colors.textMuted,
                           "This is a prefab instance: it has the components of its prefab.");
    }
    else if (!object.isFolder())
    {
        drawAddComponent(object);
    }
}

void InspectorPanel::drawComponent(GameObject& object, const ComponentInfo& component, bool canRemove)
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
            m_context.history.execute(std::make_unique<ComponentCommand>(
                m_context.scene, m_context.components, object.guid(), type.name, ComponentCommand::Action::Remove));
            removed = true;
        }
        ImGui::EndPopup();
    }

    if (open && !removed)
    {
        if (ImGui::BeginTable("properties", 2, ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch, 0.4f);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch, 0.6f);
            for (const PropertyInfo& property : type.properties)
            {
                drawProperty(object, component, property);
            }
            ImGui::EndTable();
        }
        if (m_errorComponent == type.name && !m_error.empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.error);
            ImGui::TextWrapped("Not changed: %s", m_error.c_str());
            ImGui::PopStyleColor();
        }
    }
    ImGui::PopID();
}

void InspectorPanel::drawProperty(GameObject& object, const ComponentInfo& component, const PropertyInfo& property)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(property.displayName.c_str());
    if (!property.tooltip.empty())
    {
        ImGui::SetItemTooltip("%s", property.tooltip.c_str());
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::PushID(property.name.c_str());
    ImGui::SetNextItemWidth(-FLT_MIN);

    void* data = component.get(object);
    const PropertyValue before = property.get(data);
    PropertyValue after = before;
    bool changed = false;
    switch (property.type)
    {
    case PropertyType::Bool:
    {
        bool value = std::get<bool>(before);
        changed = ImGui::Checkbox("##value", &value);
        after = value;
        break;
    }
    case PropertyType::Int:
    {
        const int minimum = property.minimum ? static_cast<int>(*property.minimum) : INT_MIN;
        const int maximum = property.maximum ? static_cast<int>(*property.maximum) : INT_MAX;
        int value = std::get<int32_t>(before);
        changed = ImGui::DragInt("##value", &value, 1.0f, minimum, maximum, "%d", floatLimits(property).flags);
        after = static_cast<int32_t>(value);
        break;
    }
    case PropertyType::Float:
    {
        const FloatLimits limits = floatLimits(property);
        float value = std::get<float>(before);
        changed = ImGui::DragFloat("##value", &value, kDragSpeed, limits.minimum, limits.maximum, "%.3f", limits.flags);
        after = value;
        break;
    }
    case PropertyType::Vec3:
    {
        const FloatLimits limits = floatLimits(property);
        glm::vec3 value = std::get<glm::vec3>(before);
        changed =
            ImGui::DragFloat3("##value", &value.x, kDragSpeed, limits.minimum, limits.maximum, "%.3f", limits.flags);
        after = value;
        break;
    }
    case PropertyType::Color:
    {
        // Edited as the colour seen on screen; stored linear.
        glm::vec3 display = glm::convertLinearToSRGB(std::get<glm::vec3>(before));
        changed = ImGui::ColorEdit3("##value", &display.x, ImGuiColorEditFlags_Float);
        after = glm::convertSRGBToLinear(display);
        break;
    }
    case PropertyType::Quat:
    {
        const glm::quat rotation = std::get<glm::quat>(before);
        const std::string key = component.type.name + "." + property.name;
        auto cached = m_eulerDegrees.find(key);
        if (cached == m_eulerDegrees.end() ||
            std::abs(glm::dot(glm::quat(glm::radians(cached->second)), rotation)) < kSameRotation)
        {
            // Adding zero turns -0 into 0, which would otherwise show as "-0.0".
            cached =
                m_eulerDegrees.insert_or_assign(key, glm::degrees(glm::eulerAngles(rotation)) + glm::vec3(0.0f)).first;
        }
        glm::vec3 degrees = cached->second;
        changed = ImGui::DragFloat3("##value", &degrees.x, kDegreesDragSpeed, 0.0f, 0.0f, "%.1f");
        ImGui::SetItemTooltip("Degrees around X, Y and Z.");
        if (changed)
        {
            cached->second = degrees;
            after = glm::quat(glm::radians(degrees));
        }
        break;
    }
    case PropertyType::String:
    {
        std::array<char, kMaxTextLength> buffer{};
        const std::string& text = std::get<std::string>(before);
        text.copy(buffer.data(), std::min(text.size(), buffer.size() - 1));
        changed = ImGui::InputText("##value", buffer.data(), buffer.size());
        after = std::string(buffer.data());
        break;
    }
    case PropertyType::Guid:
        ImGui::TextDisabled("%s", std::get<Guid>(before).toString().c_str());
        ImGui::SetItemTooltip("Chosen in the asset browser, which is not available yet.");
        break;
    case PropertyType::Enum:
    {
        const int32_t current = std::get<int32_t>(before);
        const EnumOption* option = property.findEnumOption(current);
        if (ImGui::BeginCombo("##value", option != nullptr ? option->name.c_str() : "?"))
        {
            for (const EnumOption& choice : property.enumOptions)
            {
                if (ImGui::Selectable(choice.name.c_str(), choice.value == current))
                {
                    after = choice.value;
                    changed = choice.value != current;
                }
            }
            ImGui::EndCombo();
        }
        break;
    }
    }

    if (ImGui::IsItemActivated())
    {
        m_context.history.endEdit();
    }
    if (changed)
    {
        // Validated on the component itself, then put back, so rules involving several properties are checked.
        property.set(data, after);
        const Result<void> valid = component.type.check(data);
        property.set(data, before);
        if (valid)
        {
            m_error.clear();
            m_context.history.execute(std::make_unique<SetPropertiesCommand>(
                m_context.scene, m_context.components, object.guid(), component.type.name,
                std::vector{PropertyChange{property.name, before, after}}));
            m_editing = true;
        }
        else
        {
            m_errorComponent = component.type.name;
            m_error = valid.error().message;
        }
    }
    ImGui::PopID();
}

void InspectorPanel::drawAddComponent(GameObject& object)
{
    if (ImGui::Button("Add Component", ImVec2(-FLT_MIN, 0.0f)))
    {
        ImGui::OpenPopup("add component");
    }
    ImGui::SetItemTooltip("Give this object another component, such as a light or a camera.");
    if (!ImGui::BeginPopup("add component"))
    {
        return;
    }
    const ComponentInfo* transform = m_context.components.findComponent<TransformComponent>();
    bool any = false;
    for (const ComponentInfo* component : m_context.components.components())
    {
        if (component->sceneManaged || component == transform || component->has(object))
        {
            continue;
        }
        any = true;
        if (ImGui::Selectable(component->type.displayName.c_str()))
        {
            m_context.history.execute(std::make_unique<ComponentCommand>(m_context.scene, m_context.components,
                                                                         object.guid(), component->type.name,
                                                                         ComponentCommand::Action::Add));
        }
        ImGui::SetItemTooltip("%s", component->type.description.c_str());
    }
    if (!any)
    {
        ImGui::TextDisabled("This object has every component.");
    }
    ImGui::EndPopup();
}

} // namespace rm::editor
