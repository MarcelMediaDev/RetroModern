// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/VisualGraphNodes.h
//  Description: The kinds of node a visual script can use: their pins, their settings and the Lua each one becomes.
//               The graph editor builds its menus and nodes from this list and the compiler writes code from it.
// =====================================================================================================================

#pragma once

#include "Engine/Scripting/VisualGraph.h"

#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rm
{

// What travels on a pin. Flow pins carry the order things happen in. The others carry values, and any value pin can
// be linked to any other: the type only picks the colour and the box an unlinked input shows. A wrong match shows up
// as a script error while the game runs.
enum class PinType : uint8_t
{
    Flow,
    Any,
    Number,
    Text,
    Bool,
    Object,
    Vector,
};

// What an input pin without a link holds.
enum class PinFallback : uint8_t
{
    Literal, // a value typed in the node (`literal` until the user changes it)
    Raw,     // the Lua in `raw`, for things that cannot be typed in: nothing, this object, the origin
};

struct PinSpec
{
    std::string name;  // what links and the file call the pin
    std::string label; // what the editor shows
    PinType type = PinType::Any;
    PinFallback fallback = PinFallback::Raw;
    GraphValue literal = 0.0;
    std::string raw = "nil";
};

enum class SettingType : uint8_t
{
    Choice,   // one of `options`
    Text,     // any text
    Variable, // the name of one of the graph's variables
};

struct SettingSpec
{
    std::string name;
    std::string label;
    SettingType type = SettingType::Text;
    std::vector<std::string> options; // for Choice
    std::string fallback;             // what a new node has
};

// How the node takes part in the order of execution.
enum class NodeRole : uint8_t
{
    Event,    // starts a chain when the script is called back; no flow input
    Action,   // does something, then goes on with its "then" output
    Pure,     // only gives values; no flow pins. Worked out where it is used.
    Branch,   // runs "true" or "false" by its condition
    Sequence, // runs "then1", "then2", "then3" one after the other
    ForLoop,  // runs "body" for each number from "first" to "last", then "completed"
    WhileLoop // runs "body" while its condition holds, then "completed"
};

// The Lua a node becomes. Pure nodes give an expression for one output, actions a statement (one or more lines).
struct NodeEmit
{
    // The generated script has `_text(value)`, which is tostring without ".0" after whole numbers.
    // The Lua expression of each input pin, already parenthesised where needed, by pin name.
    const std::unordered_map<std::string, std::string>* inputs = nullptr;
    // The settings as Lua: a Choice is its option as written in the list, Text and Variable are quoted strings.
    const std::unordered_map<std::string, std::string>* settings = nullptr;
    std::string_view output; // the output a Pure node is asked for
    std::string slot;        // "_v.n12_": where the node's outputs are kept when it is an event, action or loop

    [[nodiscard]] const std::string& in(std::string_view pin) const { return inputs->at(std::string(pin)); }
    [[nodiscard]] const std::string& setting(std::string_view name) const { return settings->at(std::string(name)); }
};

struct NodeKind
{
    std::string id;       // such as "flow.branch"; stored in files, so never change it
    std::string title;    // what the editor shows
    std::string category; // the group in the editor's add menu
    std::string help;     // a sentence for the tooltip
    NodeRole role = NodeRole::Pure;
    std::vector<PinSpec> inputs;
    std::vector<PinSpec> outputs;
    std::vector<SettingSpec> settings;
    // For events: the callback of the script ("onUpdate") and the names of its arguments; the first outputs after the
    // flow output hold them, in order.
    std::string callback;
    std::vector<std::string> arguments;
    std::string (*emit)(const NodeEmit&) = nullptr; // for Action and Pure nodes

    [[nodiscard]] const PinSpec* findInput(std::string_view name) const;
    [[nodiscard]] const PinSpec* findOutput(std::string_view name) const;
    [[nodiscard]] const SettingSpec* findSetting(std::string_view name) const;
};

// Every kind, grouped by category in the order the menu shows them.
[[nodiscard]] std::span<const NodeKind> nodeKinds();
// The kind with this id, or null.
[[nodiscard]] const NodeKind* findNodeKind(std::string_view id);

// A new node of the kind: its id is the graph's next free one and its settings are set to what the kind starts with.
// Returns false when the kind does not exist.
[[nodiscard]] bool addNode(VisualGraph& graph, std::string_view kind, float x, float y, int32_t& id);

} // namespace rm
