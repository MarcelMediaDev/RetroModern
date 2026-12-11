// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Panels/GraphCanvas.h
//  Description: The node canvas of the visual script editor: draws a graph's nodes and links with imgui-node-editor
//               and applies what the user does to it (moving, linking, deleting, adding nodes, typing values).
// =====================================================================================================================

#pragma once

#include "Engine/Scripting/VisualGraph.h"
#include "Engine/Scripting/VisualGraphCompiler.h"
#include "Engine/Scripting/VisualGraphNodes.h"

#include <imgui.h>

#include <cstdint>
#include <functional>
#include <set>
#include <string>

namespace ax::NodeEditor
{
struct EditorContext;
} // namespace ax::NodeEditor

namespace rm::editor
{

// What a frame of the canvas did to the graph.
struct CanvasResult
{
    bool edited = false; // links, nodes or values changed: the graph needs checking again
    bool moved = false;  // nodes were moved; the graph needs saving but not checking
};

class GraphCanvas
{
public:
    // `beforeChange` is called before the canvas changes the graph, so the owner can keep the graph for Undo. A drag
    // of a value calls it once, at its start.
    explicit GraphCanvas(std::function<void()> beforeChange);
    ~GraphCanvas();
    GraphCanvas(const GraphCanvas&) = delete;
    GraphCanvas& operator=(const GraphCanvas&) = delete;

    // Draws the graph in `size` and applies the user's changes to it. Nodes the compiler has problems with are drawn
    // with a red border. Needs a current ImGui context.
    CanvasResult draw(VisualGraph& graph, const GraphCompilation& compiled, const ImVec2& size);

    // The graph was replaced (opened, or changed by Undo): node positions are taken from it again.
    void graphReplaced(bool showAll);
    // Zooms and scrolls to show every node.
    void showAll() { m_fitFrames = 2; }
    // Destroys the node editor; call before ImGui's context is destroyed. draw() makes a new one when needed.
    void release();

private:
    struct Frame;

    void drawNode(Frame& frame, GraphNode& node);
    void drawLiteral(GraphNode& node, const PinSpec& pin);
    void drawSetting(Frame& frame, GraphNode& node, const SettingSpec& setting);
    void drawLinks(const Frame& frame);
    void handleCreate(Frame& frame);
    void handleDelete(Frame& frame);
    void handleMenus(Frame& frame);
    void drawAddMenu(Frame& frame);
    // Calls `beforeChange` when a change starts: always for a click, once per drag for a value being dragged.
    void startChange(bool singleStep);
    void endGesture();

    std::function<void()> m_beforeChange;
    ax::NodeEditor::EditorContext* m_editor = nullptr;
    std::set<int32_t> m_placed; // nodes the editor has been told the position of
    int m_fitFrames = 0;        // frames to wait before showing everything (sizes are known after the first)
    bool m_inGesture = false;
    bool m_edited = false;
    ImVec2 m_addAt{0.0f, 0.0f};
    int32_t m_menuNode = 0;
    int m_menuLink = -1;
    std::string m_search;
};

} // namespace rm::editor
