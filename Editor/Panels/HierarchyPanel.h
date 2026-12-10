// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/HierarchyPanel.h
//  Description: The hierarchy: the scene's objects as a tree in their order. Clicking selects, double-clicking
//               frames the object in the viewport.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Engine/Core/Guid.h"

#include <vector>

namespace rm
{
class GameObject;
}

namespace rm::editor
{

struct EditorContext;

class HierarchyPanel final : public IEditorPanel
{
public:
    explicit HierarchyPanel(EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "hierarchy"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    void drawObject(const GameObject& object);
    void click(const Guid& id);

    EditorContext& m_context;
    std::vector<Guid> m_rows;     // objects in the order they are drawn this frame
    std::vector<Guid> m_lastRows; // the same for the previous frame, complete when a click arrives
    Guid m_rangeAnchor;           // where Shift+click ranges start
};

} // namespace rm::editor
