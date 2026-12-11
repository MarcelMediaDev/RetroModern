// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/ToolManager.h
//  Description: The registered Scene View tools and which one is active.
// =====================================================================================================================

#pragma once

#include "Editor/Tools/ViewportTool.h"

#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace rm::editor
{

class ToolManager
{
public:
    // The tool Escape returns to.
    static constexpr std::string_view kSelectToolId = "select";

    // Takes a tool; its id must be new. The first tool added becomes active without being activated.
    IViewportTool& add(std::unique_ptr<IViewportTool> tool);

    // In the order they were added (the toolbar order).
    [[nodiscard]] std::span<const std::unique_ptr<IViewportTool>> tools() const { return m_tools; }
    [[nodiscard]] IViewportTool* find(std::string_view id) const;
    [[nodiscard]] IViewportTool* findByShortcut(char shortcut) const;
    // Asserts that a tool was added.
    [[nodiscard]] IViewportTool& active() const;

    // Deactivates the active tool and activates `id`. Returns false, changing nothing, for an unknown id. Choosing
    // the active tool again does nothing.
    bool setActive(std::string_view id, EditorContext& editor);
    // Escape: back to the Select tool. Returns false when it was active already.
    bool returnToSelect(EditorContext& editor);

private:
    std::vector<std::unique_ptr<IViewportTool>> m_tools;
    IViewportTool* m_active = nullptr;
};

} // namespace rm::editor
