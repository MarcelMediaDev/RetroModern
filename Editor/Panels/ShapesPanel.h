// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Panels/ShapesPanel.h
//  Description: The Shapes panel: a palette of the shape kinds with thumbnails; choosing one starts the Place tool.
// =====================================================================================================================
#pragma once

#include "Editor/Panels/EditorPanel.h"

namespace rm
{
class Renderer;
}

namespace rm::editor
{

struct EditorContext;

class ShapesPanel final : public IEditorPanel
{
public:
    ShapesPanel(Renderer& renderer, EditorContext& context)
        : m_renderer(renderer)
        , m_context(context)
    {
    }

    [[nodiscard]] std::string_view id() const override { return "shapes"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    Renderer& m_renderer;
    EditorContext& m_context;
};

} // namespace rm::editor