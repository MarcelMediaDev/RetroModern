// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/CommandHistory.cpp
//  Description: Implementation of the undo/redo history.
// =====================================================================================================================

#include "Editor/Commands/CommandHistory.h"

#include <algorithm>
#include <utility>

namespace rm::editor
{

void CommandHistory::execute(std::unique_ptr<ICommand> command)
{
    command->execute();
    if (std::ranges::any_of(m_undone, [this](const auto& undone) { return undone.get() == m_savedTop; }))
    {
        m_savedReachable = false;
    }
    m_undone.clear();
    if (m_editOpen && !m_done.empty() && m_done.back()->mergeWith(*command))
    {
        if (m_done.back().get() == m_savedTop)
        {
            m_savedReachable = false;
        }
        return;
    }
    m_done.push_back(std::move(command));
    if (m_done.size() > kMaxUndoSteps)
    {
        if (m_savedTop == nullptr || m_done.front().get() == m_savedTop)
        {
            m_savedReachable = false;
        }
        m_done.erase(m_done.begin());
    }
    m_editOpen = true;
}

bool CommandHistory::isModified() const
{
    return !m_savedReachable || top() != m_savedTop;
}

void CommandHistory::markSaved()
{
    m_savedTop = top();
    m_savedReachable = true;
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
    m_savedTop = nullptr;
    m_savedReachable = true;
}

} // namespace rm::editor
