// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/CommandHistory.h
//  Description: Runs editor commands and keeps them for undo and redo; merges the steps of a continuous edit.
// =====================================================================================================================

#pragma once

#include "Editor/Commands/Command.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace rm::editor
{

class CommandHistory
{
public:
    // The oldest commands are dropped beyond this many.
    static constexpr std::size_t kMaxUndoSteps = 500;
    // The oldest commands are also dropped while the undo steps hold more than this much memory (see
    // ICommand::memoryBytes()); the newest step is always kept.
    static constexpr std::size_t kDefaultMemoryBudget = std::size_t{256} * 1024 * 1024;

    // Executes the command and records it, clearing what could be redone. While an edit is ongoing (no endEdit()
    // since the last execute), the previous command may take it over (ICommand::mergeWith) so both undo together.
    void execute(std::unique_ptr<ICommand> command);

    // Ends the current continuous edit: the next command starts a new undo step. Call when a drag starts.
    void endEdit() { m_editOpen = false; }

    [[nodiscard]] bool canUndo() const { return !m_done.empty(); }
    [[nodiscard]] bool canRedo() const { return !m_undone.empty(); }
    // Empty when there is nothing to undo or redo.
    [[nodiscard]] std::string undoName() const;
    [[nodiscard]] std::string redoName() const;
    void undo();
    void redo();

    // Forgets every command; the current state counts as saved.
    void clear();

    // Whether the commands changed anything since markSaved() (or clear()). Undoing back to the saved state counts
    // as unchanged; once the saved state can no longer be reached by undo or redo, it stays changed until saved.
    [[nodiscard]] bool isModified() const;
    void markSaved();

    void setMemoryBudget(std::size_t bytes);
    // What the undo steps hold now.
    [[nodiscard]] std::size_t memoryBytes() const;
    [[nodiscard]] std::size_t undoStepCount() const { return m_done.size(); }

private:
    [[nodiscard]] const ICommand* top() const { return m_done.empty() ? nullptr : m_done.back().get(); }
    // Drops the oldest commands beyond the step limit and the memory budget.
    void trim();

    std::vector<std::unique_ptr<ICommand>> m_done;
    std::vector<std::unique_ptr<ICommand>> m_undone;
    bool m_editOpen = false;
    std::size_t m_memoryBudget = kDefaultMemoryBudget;
    // The saved state is the one with this command on top of m_done (nullptr: nothing done).
    const ICommand* m_savedTop = nullptr;
    bool m_savedReachable = true;
};

} // namespace rm::editor
