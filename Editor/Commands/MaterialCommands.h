// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Commands/MaterialCommands.h
//  Description: Undoable edits of user material (.rmmat) files.
// =====================================================================================================================
#pragma once

#include "Editor/Commands/Command.h"
#include "Engine/Serialization/MaterialSerializer.h"

#include <filesystem>
#include <functional>
#include <string>

namespace rm::editor
{

// Writes `after` into the material file; undo writes `before` back. `written` runs after every write, so the asset
// database imports the file again.
class EditMaterialCommand final : public ICommand
{
public:
    EditMaterialCommand(std::filesystem::path file, MaterialFile before, MaterialFile after,
                        std::function<void()> written);

    [[nodiscard]] std::string name() const override { return "Edit Material"; }
    void execute() override { write(m_after); }
    void undo() override { write(m_before); }

private:
    void write(const MaterialFile& material) const;

    std::filesystem::path m_file;
    MaterialFile m_before;
    MaterialFile m_after;
    std::function<void()> m_written;
};

} // namespace rm::editor
