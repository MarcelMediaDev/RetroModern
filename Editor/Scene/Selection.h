// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Selection.h
//  Description: The objects selected in the editor, shared by the hierarchy, the viewport and the inspector. Stored
//               as GUIDs in the order they were selected; the last one is the active object (the gizmo's pivot).
//               GUIDs may name objects that no longer exist; look them up before use.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <cstddef>
#include <span>
#include <vector>

namespace rm
{
class Scene;
}

namespace rm::editor
{

class Selection
{
public:
    // Selects only this object.
    void select(const Guid& object);
    // Adds the object (or moves it to the end) and makes it the active one.
    void add(const Guid& object);
    // Removes the object if selected, adds it otherwise.
    void toggle(const Guid& object);
    // Replaces the selection; the last object becomes the active one. Duplicates and nil GUIDs are dropped.
    void set(std::span<const Guid> objects);
    void clear() { m_objects.clear(); }

    // The active object: the last one selected. Nil when nothing is selected.
    [[nodiscard]] const Guid& object() const;
    [[nodiscard]] std::span<const Guid> objects() const { return m_objects; }
    [[nodiscard]] std::size_t count() const { return m_objects.size(); }
    [[nodiscard]] bool empty() const { return m_objects.empty(); }
    [[nodiscard]] bool isSelected(const Guid& object) const;

private:
    void remove(const Guid& object);

    std::vector<Guid> m_objects;
};

// The selected objects that exist in `scene` and have no selected ancestor, in selection order: what deleting,
// duplicating or moving the selection acts on (children follow their parent).
[[nodiscard]] std::vector<Guid> selectedRoots(Scene& scene, const Selection& selection);

} // namespace rm::editor
