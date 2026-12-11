// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Panels/ToolSettingsPanel.h
//  Description: Shows the active Scene View tool: what it is for, what the mouse does and its settings.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"

namespace rm::editor
{

struct EditorContext;

class ToolSettingsPanel final : public IEditorPanel
{
public:
    explicit ToolSettingsPanel(EditorContext& context)
        : m_context(context)
    {
    }

    [[nodiscard]] std::string_view id() const override { return "tool-settings"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    EditorContext& m_context;
};

} // namespace rm::editor
