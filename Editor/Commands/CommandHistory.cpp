// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/CommandHistory.cpp
//  Description: Implementation of the undo/redo history.
// =====================================================================================================================

#include "Editor/Commands/CommandHistory.h"

#include <utility>

namespace rm::editor
{

void CommandHistory::execute(std::unique_ptr<ICommand> command)
{
    command->execute();
    m_undone.clear();
    if (m_editOpen && !m_done.empty() && m_done.back()->mergeWith(*command))
    {
        return;
    }
    m_done.push_back(std::move(command));
    if (m_done.size() > kMaxUndoSteps)
    {
        m_done.erase(m_done.begin());
    }
    m_editOpen = true;
}

std::string CommandHistory::undoName() const
{
    return m_done.empty() ? std::string() : m_done.back()->name();
}

std::string CommandHistory::redoName() const
{
    return m_undone.empty() ? std::string() : m_undone.back()->name();
}

void CommandHistory::undo()
{
    if (m_done.empty())
    {
        return;
    }
    m_editOpen = false;
    std::unique_ptr<ICommand> command = std::move(m_done.back());
    m_done.pop_back();
    command->undo();
    m_undone.push_back(std::move(command));
}

void CommandHistory::redo()
{
    if (m_undone.empty())
    {
        return;
    }
    m_editOpen = false;
    std::unique_ptr<ICommand> command = std::move(m_undone.back());
    m_undone.pop_back();
    command->execute();
    m_done.push_back(std::move(command));
}

void CommandHistory::clear()
{
    m_done.clear();
    m_undone.clear();
    m_editOpen = false;
}

} // namespace rm::editor
