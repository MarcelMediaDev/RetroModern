// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/CommandGroup.h
//  Description: Several commands that undo and redo as one step, e.g. one edit applied to every selected object.
// =====================================================================================================================

#pragma once

#include "Editor/Commands/Command.h"

#include <memory>
#include <string>
#include <vector>

namespace rm::editor
{

class CommandGroup final : public ICommand
{
public:
    // Asserts that there is at least one command.
    CommandGroup(std::string name, std::vector<std::unique_ptr<ICommand>> commands);

    [[nodiscard]] std::string name() const override { return m_name; }
    // In order; undo goes in reverse order.
    void execute() override;
    void undo() override;
    [[nodiscard]] std::size_t memoryBytes() const override;
    // A group of as many commands whose commands merge one by one with these.
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    std::string m_name;
    std::vector<std::unique_ptr<ICommand>> m_commands;
};

} // namespace rm::editor
