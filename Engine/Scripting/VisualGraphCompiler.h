// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/VisualGraphCompiler.h
//  Description: Checks a visual script and writes the Lua script it stands for.
// =====================================================================================================================

#pragma once

#include "Engine/Scripting/VisualGraph.h"

#include <cstdint>
#include <string>
#include <vector>

namespace rm
{

// Something wrong with the graph.
struct GraphProblem
{
    int32_t node = 0; // the node it is about, or 0 for the graph as a whole
    std::string message;
};

struct GraphCompilation
{
    std::string lua;                    // empty when there are problems
    std::vector<GraphProblem> problems; // in the order they were found

    [[nodiscard]] bool ok() const { return problems.empty(); }
};

// Turns the graph into the text of a Lua script that returns a table of callbacks, as a hand-written script does:
//   - every event node becomes its callback (onStart, onUpdate, ...), and several nodes of one event run in order;
//   - what follows an event through its flow pins becomes the statements of the callback, in order: an action is a
//     statement, Branch an `if`, For Loop and While Loop loops, Sequence its three chains one after the other;
//   - a node without flow pins is worked out where its value is used, so a value used twice is worked out twice
//     (Random gives two numbers, Find Object looks twice); what an action, loop or event gives is kept for the length
//     of the callback;
//   - the graph's variables are the script's `properties`, and Get/Set Variable read and write `self.properties`.
// Fails with every problem found, none of them stopping the check of the others: unknown node kinds, links between
// pins that do not exist or do not match (flow to value), a value input with two links, a flow output with two, a
// variable that is not declared, a setting that is not one of the options, and flow or values that go in a circle.
// A graph without events compiles to a script that does nothing.
[[nodiscard]] GraphCompilation compileGraph(const VisualGraph& graph);

// The problems as lines of text ("Node 4 (Branch): ..."), for the Console.
[[nodiscard]] std::string describeProblems(const VisualGraph& graph, const std::vector<GraphProblem>& problems);

} // namespace rm
