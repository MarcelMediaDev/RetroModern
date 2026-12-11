// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/InspectorDrawers.h
//  Description: Custom inspector drawers: per component, a function that draws the component's rows instead of one
//               generated row per property. Drawers can leave properties out, add rows and use the generated rows.
// =====================================================================================================================

#pragma once

#include "Editor/Assets/AssetCatalog.h"

#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace rm
{
class GameObject;
struct ComponentInfo;
struct PropertyInfo;
} // namespace rm

namespace rm::editor
{

struct EditorContext;

// What a drawer works with. It is called inside the component's two-column table (PropertyEditor::beginRows).
struct ComponentDrawContext
{
    EditorContext& editor;
    const ComponentInfo& component;
    std::span<const GameObject> objects; // every inspected object has the component; the active one is last
    std::function<void(const PropertyInfo&)> drawProperty; // the generated row of one property, for all objects
    // A row picking a GUID property's value among the resources of a kind (PropertyEditor::drawChoice).
    std::function<void(const PropertyInfo&, ResourceKind)> drawResourceProperty;
};

using ComponentDrawer = std::function<void(const ComponentDrawContext&)>;

class InspectorDrawers
{
public:
    // Asserts that the component has no drawer yet.
    void add(std::string component, ComponentDrawer drawer);
    // The drawer of a component (by ComponentInfo type name), or null for the generated rows.
    [[nodiscard]] const ComponentDrawer* find(std::string_view component) const;

private:
    std::vector<std::pair<std::string, ComponentDrawer>> m_drawers;
};

// The editor's drawers: Light shows only the properties of its light type; Camera adds Align with Scene View; Mesh
// Renderer picks its mesh and material from the registered ones; Shape offers Make Editable and Editable Mesh Reset to
// Shape; UI Rect hides its placement while it stretches and UI Image picks its texture and UI Text its font among the
// project's.
void addBuiltinDrawers(InspectorDrawers& drawers);

} // namespace rm::editor
