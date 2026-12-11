// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/PropertyEditor.cpp
//  Description: Implementation of the property editor.
// =====================================================================================================================

#include "Editor/Inspector/PropertyEditor.h"

#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Inspector/InspectorRules.h"
#include "Editor/UI/Theme.h"
#include "Engine/Scene/TypeInfo.h"

#include <glm/geometric.hpp>
#include <glm/gtc/color_space.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstring>
#include <format>
#include <optional>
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

PropertyEditor::PropertyEditor(CommandHistory& history)
    : m_history(history)
{
}

void PropertyEditor::reset()
{
    m_eulerDegrees.clear();
    m_errorType.clear();
    m_error.clear();
}

bool PropertyEditor::beginRows(const char* id)
{
    if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingStretchProp))
    {
        return false;
    }
    ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch, 0.4f);
    ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch, 0.6f);
    return true;
}

void PropertyEditor::endRows()
{
    ImGui::EndTable();
}

void PropertyEditor::beginRow(const std::string& label, const std::string& tooltip)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label.c_str());
    if (!tooltip.empty())
    {
        ImGui::SetItemTooltip("%s", tooltip.c_str());
    }
    ImGui::TableSetColumnIndex(1);
    ImGui::SetNextItemWidth(-FLT_MIN);
}

void PropertyEditor::draw(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
                          const MakeCommand& makeCommand, const std::string& key)
{
    if (targets.empty())
    {
        return;
    }
    beginRow(property.displayName, property.tooltip);
    ImGui::PushID(property.name.c_str());

    const PropertyValue shown = property.get(targets.back());
    const bool mixed = std::ranges::any_of(targets, [&](void* target) { return property.get(target) != shown; });
    if (mixed)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
    }
    PropertyValue edited = shown;
    bool changed = false;
    const char* note = nullptr;
    switch (property.type)
    {
    case PropertyType::Bool:
    {
        bool value = std::get<bool>(shown);
        changed = ImGui::Checkbox("##value", &value);
        edited = value;
        break;
    }
    case PropertyType::Int:
    {
        const int minimum = property.minimum ? static_cast<int>(*property.minimum) : INT_MIN;
        const int maximum = property.maximum ? static_cast<int>(*property.maximum) : INT_MAX;
        int value = std::get<int32_t>(shown);
        changed = ImGui::DragInt("##value", &value, 1.0f, minimum, maximum, "%d", floatLimits(property).flags);
        edited = static_cast<int32_t>(value);
        break;
    }
    case PropertyType::Float:
    {
        const FloatLimits limits = floatLimits(property);
        float value = std::get<float>(shown);
        changed = ImGui::DragFloat("##value", &value, kDragSpeed, limits.minimum, limits.maximum, "%.3f", limits.flags);
        edited = value;
        break;
    }
    case PropertyType::Vec3:
    {
        const FloatLimits limits = floatLimits(property);
        glm::vec3 value = std::get<glm::vec3>(shown);
        changed =
            ImGui::DragFloat3("##value", &value.x, kDragSpeed, limits.minimum, limits.maximum, "%.3f", limits.flags);
        edited = value;
        break;
    }
    case PropertyType::Color:
    {
        // Edited as the colour seen on screen; stored linear.
        glm::vec3 display = glm::convertLinearToSRGB(std::get<glm::vec3>(shown));
        changed = ImGui::ColorEdit3("##value", &display.x, ImGuiColorEditFlags_Float);
        edited = glm::convertSRGBToLinear(display);
        break;
    }
    case PropertyType::Quat:
    {
        const glm::quat rotation = std::get<glm::quat>(shown);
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
        note = "Degrees around X, Y and Z.";
        if (changed)
        {
            cached->second = degrees;
            edited = glm::quat(glm::radians(degrees));
        }
        break;
    }
    case PropertyType::String:
    {
        std::array<char, kMaxTextLength> buffer{};
        const std::string& text = std::get<std::string>(shown);
        text.copy(buffer.data(), std::min(text.size(), buffer.size() - 1));
        changed = ImGui::InputText("##value", buffer.data(), buffer.size());
        edited = std::string(buffer.data());
        break;
    }
    case PropertyType::Guid:
        ImGui::TextDisabled("%s", std::get<Guid>(shown).toString().c_str());
        note = "A reference by GUID, set by the editor.";
        break;
    case PropertyType::Table:
        ImGui::TextDisabled("%zu values", std::get<ValueTable>(shown).size());
        note = "Named values, edited by the component's own section.";
        break;
    case PropertyType::Enum:
    {
        const int32_t current = std::get<int32_t>(shown);
        const EnumOption* option = property.findEnumOption(current);
        if (ImGui::BeginCombo("##value", option != nullptr ? option->name.c_str() : "?"))
        {
            for (const EnumOption& choice : property.enumOptions)
            {
                if (ImGui::Selectable(choice.name.c_str(), choice.value == current))
                {
                    edited = choice.value;
                    changed = choice.value != current || mixed;
                }
            }
            ImGui::EndCombo();
        }
        break;
    }
    }
    if (mixed)
    {
        ImGui::PopStyleColor();
        ImGui::SetItemTooltip("%s%sThe selected objects have different values; a change sets all of them.",
                              note != nullptr ? note : "", note != nullptr ? "\n" : "");
    }
    else if (note != nullptr)
    {
        ImGui::SetItemTooltip("%s", note);
    }

    if (ImGui::IsItemActivated())
    {
        m_history.endEdit();
    }
    if (changed)
    {
        apply(type, property, targets, shown, edited, makeCommand);
    }
    ImGui::PopID();
}

void PropertyEditor::drawChoice(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
                                const MakeCommand& makeCommand, std::span<const ResourceChoice> choices,
                                const std::function<std::string(const Guid&)>& nameOf, const char* payloadType)
{
    if (targets.empty())
    {
        return;
    }
    beginRow(property.displayName, property.tooltip);
    ImGui::PushID(property.name.c_str());
    const PropertyValue shown = property.get(targets.back());
    const Guid current = std::get<Guid>(shown);
    const bool mixed = std::ranges::any_of(targets, [&](void* target) { return property.get(target) != shown; });
    std::optional<Guid> chosen;
    const std::string preview = mixed ? std::string("Different values") : nameOf(current);
    if (mixed)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
    }
    const bool open = ImGui::BeginCombo("##value", preview.c_str());
    if (mixed)
    {
        ImGui::PopStyleColor();
    }
    if (open)
    {
        for (const ResourceChoice& choice : choices)
        {
            if (ImGui::Selectable(choice.name.c_str(), !mixed && choice.id == current))
            {
                chosen = choice.id;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("%s", mixed ? "The selected objects use different ones; a choice sets all of them.\nPick "
                                        "one from the list, or drag one here from the Asset Browser."
                                      : "Pick one from the list, or drag one here from the Asset Browser.");
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(payloadType);
            payload != nullptr && payload->DataSize == static_cast<int>(sizeof(Guid)))
        {
            Guid dropped;
            std::memcpy(&dropped, payload->Data, sizeof(Guid));
            chosen = dropped;
        }
        ImGui::EndDragDropTarget();
    }
    if (chosen && (mixed || *chosen != current))
    {
        // Each choice is its own undo step.
        m_history.endEdit();
        apply(type, property, targets, shown, *chosen, makeCommand);
    }
    ImGui::PopID();
}

void PropertyEditor::apply(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
                           const PropertyValue& shown, const PropertyValue& edited, const MakeCommand& makeCommand)
{
    // Validated on each instance itself, then put back, so rules involving several properties are checked.
    std::vector<PropertyChange> changes;
    for (void* target : targets)
    {
        const PropertyValue before = property.get(target);
        const PropertyValue after = editedValue(shown, edited, before, property.type);
        property.set(target, after);
        const Result<void> valid = type.check(target);
        property.set(target, before);
        if (!valid)
        {
            m_errorType = type.name;
            m_error = valid.error().message;
            return;
        }
        changes.push_back(PropertyChange{property.name, before, after});
    }
    m_error.clear();
    std::vector<std::unique_ptr<ICommand>> commands;
    for (std::size_t index = 0; index < changes.size(); ++index)
    {
        commands.push_back(makeCommand(index, std::move(changes[index])));
    }
    if (commands.size() == 1)
    {
        m_history.execute(std::move(commands.front()));
    }
    else
    {
        m_history.execute(std::make_unique<CommandGroup>(
            std::format("Change {} of {} Objects", property.displayName, commands.size()), std::move(commands)));
    }
    m_editing = true;
}

void PropertyEditor::drawRefusal(const TypeInfo& type) const
{
    if (m_errorType == type.name && !m_error.empty())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.error);
        ImGui::TextWrapped("Not changed: %s", m_error.c_str());
        ImGui::PopStyleColor();
    }
}

void PropertyEditor::endFrame()
{
    if (m_editing && !ImGui::IsAnyItemActive())
    {
        m_history.endEdit();
        m_editing = false;
    }
}

} // namespace rm::editor
