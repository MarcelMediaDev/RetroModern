// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/PanelRegistry.h
//  Description: Owns the editor panels, draws the open ones each UI frame and lists them in the View menu.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"

#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace rm::editor
{

class PanelRegistry
{
public:
    // Adds a panel; ids must be unique. Returns the panel, which lives as long as the registry.
    template <typename Panel, typename... Args>
    Panel& emplace(Args&&... args)
    {
        auto panel = std::make_unique<Panel>(std::forward<Args>(args)...);
        Panel& result = *panel;
        add(std::move(panel));
        return result;
    }

    // The panel with this id, or null.
    [[nodiscard]] IEditorPanel* find(std::string_view id) const;

    // Draws every open panel in its own window. Call inside a UI frame, after the dockspace.
    void draw();

    // One check-marked menu item per panel that opens or closes it. Call inside an open menu.
    void drawMenuItems();

    // Opens the panels with these ids and closes the others.
    void showOnly(std::span<const std::string_view> ids);

private:
    void add(std::unique_ptr<IEditorPanel> panel);

    std::vector<std::unique_ptr<IEditorPanel>> m_panels;
};

} // namespace rm::editor
