// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Panels/GraphPanel.h
//  Description: The visual script editor: the node canvas, the graph's variables and the Lua it compiles to, with
//               Save, Undo and Redo for the graph being edited.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Editor/Panels/GraphCanvas.h"
#include "Engine/Scripting/VisualGraph.h"
#include "Engine/Scripting/VisualGraphCompiler.h"

#include <string>
#include <vector>

namespace rm::editor
{

struct EditorContext;

class GraphPanel final : public IEditorPanel
{
public:
    explicit GraphPanel(EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "graph"; }
    [[nodiscard]] const char* displayName() const override;
    [[nodiscard]] PanelSize defaultSize() const override { return {900.0f, 560.0f}; }
    void onImGui() override;

    // Shows the visual script `script` (a path such as "Scripts/Lua/door.rmgraph") of the open project, saving the
    // graph that was open first. A file that cannot be read is shown as the reason.
    void open(const std::string& script);
    // Writes the graph if it has unsaved changes, so playing uses what the editor shows. Returns false when it
    // could not.
    bool saveIfDirty();
    // Whether the panel's window has the keyboard, so the editor leaves Delete, Ctrl+S and Ctrl+Z to it.
    [[nodiscard]] bool hasFocus() const { return m_focused; }
    // Frees the node editor; call before ImGui shuts down.
    void shutdown() { m_canvas.release(); }

private:
    void drawToolbar();
    void drawGraphTab();
    void drawVariablesTab();
    void drawLuaTab();
    void handleShortcuts();
    bool save();
    // Keeps the graph for Undo before a change.
    void keepForUndo();
    void undo();
    void redo();
    void replaceGraph(VisualGraph graph);
    void renameVariable(std::size_t index, const std::string& name);
    void check() { m_compiled = compileGraph(m_graph); }

    EditorContext& m_context;
    GraphCanvas m_canvas;
    std::string m_script; // empty while no graph is open
    std::string m_loadError;
    VisualGraph m_graph;
    GraphCompilation m_compiled;
    std::vector<VisualGraph> m_undo;
    std::vector<VisualGraph> m_redo;
    bool m_dirty = false;
    bool m_focused = false;
    bool m_inVariableGesture = false;
};

} // namespace rm::editor