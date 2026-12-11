// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/ToolManager.cpp
//  Description: Implementation of the tool registry.
// =====================================================================================================================

#include "Editor/Tools/ToolManager.h"

#include "Engine/Core/Assert.h"

#include <utility>

namespace rm::editor
{

IViewportTool& ToolManager::add(std::unique_ptr<IViewportTool> tool)
{
    RM_ASSERT(tool != nullptr, "A tool is needed");
    RM_ASSERT(find(tool->id()) == nullptr, "Tool ids are unique");
    m_tools.push_back(std::move(tool));
    if (m_active == nullptr)
    {
        m_active = m_tools.back().get();
    }
    return *m_tools.back();
}

IViewportTool* ToolManager::find(std::string_view id) const
{
    for (const std::unique_ptr<IViewportTool>& tool : m_tools)
    {
        if (tool->id() == id)
        {
            return tool.get();
        }
    }
    return nullptr;
}

IViewportTool* ToolManager::findByShortcut(char shortcut) const
{
    if (shortcut == 0)
    {
        return nullptr;
    }
    for (const std::unique_ptr<IViewportTool>& tool : m_tools)
    {
        if (tool->shortcut() == shortcut)
        {
            return tool.get();
        }
    }
    return nullptr;
}

IViewportTool& ToolManager::active() const
{
    RM_ASSERT(m_active != nullptr, "No tool was added");
    return *m_active;
}

bool ToolManager::setActive(std::string_view id, EditorContext& editor)
{
    IViewportTool* next = find(id);
    if (next == nullptr)
    {
        return false;
    }
    if (next == m_active)
    {
        return true;
    }
    if (m_active != nullptr)
    {
        m_active->onDeactivate(editor);
    }
    m_active = next;
    m_active->onActivate(editor);
    return true;
}

bool ToolManager::returnToSelect(EditorContext& editor)
{
    if (m_active != nullptr && m_active->id() == kSelectToolId)
    {
        return false;
    }
    return setActive(kSelectToolId, editor);
}

} // namespace rm::editor
