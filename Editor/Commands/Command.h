// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/Command.h
//  Description: Interface of an undoable editor command. Commands refer to objects by GUID and keep the values they
//               need to undo, never pointers into the scene.
// =====================================================================================================================

#pragma once

#include <string>

namespace rm::editor
{

class ICommand
{
public:
    virtual ~ICommand() = default;

    // Shown in the Edit menu after "Undo" or "Redo", e.g. "Change Position".
    [[nodiscard]] virtual std::string name() const = 0;
    // Makes the change; also used to redo it.
    virtual void execute() = 0;
    virtual void undo() = 0;
    // Whether mergeWith(next) would succeed; changes nothing.
    [[nodiscard]] virtual bool canMergeWith(const ICommand& /*next*/) const { return false; }
    // Takes over `next`, a command executed after this one in the same continuous edit (a drag), so both undo in
    // one step. Returns false, changing nothing, when `next` changes something else.
    [[nodiscard]] virtual bool mergeWith(const ICommand& /*next*/) { return false; }
};

} // namespace rm::editor
