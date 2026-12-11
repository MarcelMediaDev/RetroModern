// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/VisualGraph.h
//  Description: A visual script: nodes with pins, the links between them and the variables, as the graph editor
//               edits it and a .rmgraph file stores it. compileGraph() turns it into a Lua script.
// =====================================================================================================================

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rm
{

// The file a graph is saved in. It sits in the project's Scripts/Lua folder next to the .lua scripts and is used the
// same way, as the script of a Script component.
inline constexpr std::string_view kGraphExtension = ".rmgraph";

// A number, true or false, or text: what a variable holds and what an input pin that has no link holds.
using GraphValue = std::variant<double, bool, std::string>;

struct GraphNode
{
    int32_t id = 0;   // unique in the graph, 1 or more
    std::string kind; // the id of a NodeKind, such as "flow.branch"
    float x = 0.0f;   // position in the editor
    float y = 0.0f;
    // What the node's kind lets you set: the value of an input pin that has no link, and its settings, by name.
    std::map<std::string, GraphValue> values;

    bool operator==(const GraphNode&) const = default;
};

// A link from an output pin to an input pin. Pins are named as the node's kind names them.
struct GraphLink
{
    int32_t fromNode = 0;
    std::string fromPin;
    int32_t toNode = 0;
    std::string toPin;

    bool operator==(const GraphLink&) const = default;
};

// A setting of the script. The variable becomes an entry of the script's `properties`, so an object that uses the
// graph can give its own value; the type of `value` is the type of the variable.
struct GraphVariable
{
    std::string name; // letters, digits and '_', not starting with a digit
    GraphValue value = 0.0;

    bool operator==(const GraphVariable&) const = default;
};

struct VisualGraph
{
    std::vector<GraphVariable> variables;
    std::vector<GraphNode> nodes;
    std::vector<GraphLink> links;

    bool operator==(const VisualGraph&) const = default;

    // The node with this id, or null.
    [[nodiscard]] const GraphNode* findNode(int32_t id) const;
    [[nodiscard]] GraphNode* findNode(int32_t id);
    // An id no node has.
    [[nodiscard]] int32_t unusedNodeId() const;
};

} // namespace rm
