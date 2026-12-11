// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/CommandGroup.cpp
//  Description: Implementation of the command group.
// =====================================================================================================================

#include "Editor/Commands/CommandGroup.h"

#include "Engine/Core/Assert.h"

#include <ranges>

namespace rm::editor
{

CommandGroup::CommandGroup(std::string name, std::vector<std::unique_ptr<ICommand>> commands)
    : m_name(std::move(name))
    , m_commands(std::move(commands))
{
    RM_ASSERT(!m_commands.empty(), "A command group needs at least one command");
}

void CommandGroup::execute()
{
    for (const std::unique_ptr<ICommand>& command : m_commands)
    {
        command->execute();
    }
}

void CommandGroup::undo()
{
    for (const std::unique_ptr<ICommand>& command : std::views::reverse(m_commands))
    {
        command->undo();
    }
}

std::size_t CommandGroup::memoryBytes() const
{
    std::size_t total = 64;
    for (const std::unique_ptr<ICommand>& command : m_commands)
    {
        total += command->memoryBytes();
    }
    return total;
}

bool CommandGroup::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const CommandGroup*>(&next);
    if (other == nullptr || other->m_commands.size() != m_commands.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < m_commands.size(); ++i)
    {
        if (!m_commands[i]->canMergeWith(*other->m_commands[i]))
        {
            return false;
        }
    }
    return true;
}

bool CommandGroup::mergeWith(const ICommand& next)
{
    // All or nothing, so every pair is checked before any of them changes.
    if (!canMergeWith(next))
    {
        return false;
    }
    const auto& other = static_cast<const CommandGroup&>(next);
    for (std::size_t i = 0; i < m_commands.size(); ++i)
    {
        [[maybe_unused]] const bool merged = m_commands[i]->mergeWith(*other.m_commands[i]);
        RM_ASSERT(merged, "canMergeWith() and mergeWith() disagree");
    }
    return true;
}

} // namespace rm::editor
