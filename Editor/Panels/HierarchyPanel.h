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

    EditorContext& m_context;
};

} // namespace rm::editor
