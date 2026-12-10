// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/InspectorPanel.h
//  Description: The inspector: the selected object's components with an editor for every property, generated from
//               the component metadata. Every change is an undoable command and is validated before it is made.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Engine/Core/Guid.h"

#include <glm/vec3.hpp>

#include <string>
#include <unordered_map>

namespace rm
{
class GameObject;
struct ComponentInfo;
struct PropertyInfo;
} // namespace rm

namespace rm::editor
{

struct EditorContext;

class InspectorPanel final : public IEditorPanel
{
public:
    explicit InspectorPanel(EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "inspector"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    void drawObject(GameObject& object);
    void drawComponent(GameObject& object, const ComponentInfo& component, bool canRemove);
    void drawProperty(GameObject& object, const ComponentInfo& component, const PropertyInfo& property);
    void drawAddComponent(GameObject& object);

    EditorContext& m_context;
    // The object the state below belongs to; it is reset when the selection changes.
    Guid m_object;
    // Euler angles in degrees as last typed, per "component.property", so a rotation shows the numbers the user
    // entered instead of an equivalent set recomputed from the quaternion.
    std::unordered_map<std::string, glm::vec3> m_eulerDegrees;
    // Why the last change was refused, shown under its component until the next change is accepted.
    std::string m_errorComponent;
    std::string m_error;
    // A change was made since the inspector's widgets were last all released.
    bool m_editing = false;
};

} // namespace rm::editor
