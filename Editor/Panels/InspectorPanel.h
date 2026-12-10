// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/InspectorPanel.h
//  Description: The inspector: the components the selected objects share, with an editor for every property
//               generated from the component metadata or drawn by a custom drawer, or the scene's environment (sky
//               and fog) when nothing is selected. Every change is an undoable command, validated before it is made,
//               and applies to every selected object.
// =====================================================================================================================

#pragma once

#include "Editor/Inspector/InspectorDrawers.h"
#include "Editor/Inspector/PropertyEditor.h"
#include "Editor/Panels/EditorPanel.h"
#include "Engine/Core/Guid.h"

#include <span>
#include <vector>

namespace rm
{
class GameObject;
class Scene;
struct ComponentInfo;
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
    void drawObjects(std::span<GameObject> objects);
    void drawComponent(std::span<GameObject> objects, const ComponentInfo& component, bool canRemove);
    void drawAddComponent(std::span<GameObject> objects);
    void drawEnvironment(Scene& scene);

    EditorContext& m_context;
    InspectorDrawers m_drawers;
    PropertyEditor m_properties;
    // The objects the property editor's state belongs to; it is reset when the selection changes.
    std::vector<Guid> m_inspected;
};

} // namespace rm::editor
