// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Commands/MaterialCommands.cpp
//  Description: Implementation of the material file commands.
// =====================================================================================================================
#include "Editor/Commands/MaterialCommands.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"

#include <utility>

namespace rm::editor
{

EditMaterialCommand::EditMaterialCommand(std::filesystem::path file, MaterialFile before, MaterialFile after,
                                         std::function<void()> written)
    : m_file(std::move(file))
    , m_before(std::move(before))
    , m_after(std::move(after))
    , m_written(std::move(written))
{
}

void EditMaterialCommand::write(const MaterialFile& material) const
{
    if (const Result<void> saved = saveMaterial(m_file, material); !saved)
    {
        RM_LOG_ERROR("Editor", "Could not save {}: {}", pathToUtf8(m_file), saved.error().message);
        return;
    }
    if (m_written)
    {
        m_written();
    }
}

} // namespace rm::editor
