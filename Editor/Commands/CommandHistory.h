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

    void clear();

private:
    std::vector<std::unique_ptr<ICommand>> m_done;
    std::vector<std::unique_ptr<ICommand>> m_undone;
    bool m_editOpen = false;
};

} // namespace rm::editor
