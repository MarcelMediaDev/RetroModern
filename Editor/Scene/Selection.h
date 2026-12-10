// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Selection.h
//  Description: The object selected in the editor, shared by the hierarchy and the viewport. Stored as a GUID, so
//               it may name an object that no longer exists; look it up before use.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

namespace rm::editor
{

class Selection
{
public:
    void select(const Guid& object) { m_object = object; }
    void clear() { m_object = Guid(); }

    // Nil when nothing is selected.
    [[nodiscard]] const Guid& object() const { return m_object; }
    [[nodiscard]] bool isSelected(const Guid& object) const { return m_object.isValid() && m_object == object; }

private:
    Guid m_object;
};

} // namespace rm::editor
