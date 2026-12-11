// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseGraphs.cpp
//  Description: The visual scripts of the Showcase project (Visual Lab): Bobbing, Pulse, Rainbow, Pad and
//               SecretButton, written as .rmgraph files next to the Lua scripts. Open them in the editor with
//               "Edit Visual Script" on any object that uses one.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseBuilder.h"

#include "Engine/Scripting/VisualGraph.h"
#include "Engine/Serialization/VisualGraphSerializer.h"

#include <catch2/catch_test_macros.hpp>

#include <map>
#include <string>
#include <utility>

namespace rm::showcase
{

namespace
{

using Values = std::map<std::string, GraphValue>;

// Collects the nodes and links of one graph; `column` and `row` place a node on the editor's canvas.
class GraphMaker
{
public:
    void variable(std::string name, GraphValue value) { m_graph.variables.push_back({std::move(name), std::move(value)}); }

    int node(const std::string& kind, int column, int row, Values values = {})
    {
        const int32_t id = m_graph.unusedNodeId();
        m_graph.nodes.push_back(GraphNode{.id = id,
                                          .kind = kind,
                                          .x = static_cast<float>(column) * 250.0f,
                                          .y = static_cast<float>(row) * 130.0f,
                                          .values = std::move(values)});
        return id;
    }

    void link(int from, const std::string& fromPin, int to, const std::string& toPin)
    {
        m_graph.links.push_back(GraphLink{from, fromPin, to, toPin});
    }

    // Shorthands for the nodes used often.
    int get(const std::string& variableName, int column, int row)
    {
        return node("var.get", column, row, {{"variable", variableName}});
    }
    int set(const std::string& variableName, int column, int row)
    {
        return node("var.set", column, row, {{"variable", variableName}});
    }
    int operate(const std::string& op, int column, int row, Values values = {})
    {
        values["operator"] = op;
        return node("math.operate", column, row, std::move(values));
    }
    int function(const std::string& name, int column, int row)
    {
        return node("math.function", column, row, {{"function", name}});
    }

    // time = time + delta, the first thing every animated graph does on Update.
    int advanceTime(int column, int row)
    {
        const int update = node("event.update", column, row);
        const int time = get("time", column, row + 1);
        const int sum = operate("add", column + 1, row + 1);
        const int store = set("time", column + 2, row);
        link(update, "delta", sum, "b");
        link(time, "value", sum, "a");
        link(sum, "result", store, "value");
        link(update, "then", store, "in");
        return store;
    }

    void save(const std::filesystem::path& path) const
    {
        REQUIRE(saveGraph(path, m_graph));
    }

private:
    VisualGraph m_graph;
};

// Moves the object up and down around where it started.
void bobbing(const std::filesystem::path& file)
{
    GraphMaker g;
    g.variable("speed", 2.0);
    g.variable("height", 0.4);
    g.variable("time", 0.0);
    g.variable("baseX", 0.0);
    g.variable("baseY", 0.0);
    g.variable("baseZ", 0.0);

    // On Start: remember where the object is.
    const int start = g.node("event.start", 0, 0);
    const int self = g.node("object.self", 0, 1);
    const int position = g.node("object.get_property", 1, 1, {{"component", "Transform"}, {"property", "position"}});
    const int split = g.node("math.break_vector", 2, 1);
    const int setX = g.set("baseX", 3, 0);
    const int setY = g.set("baseY", 4, 0);
    const int setZ = g.set("baseZ", 5, 0);
    g.link(start, "then", setX, "in");
    g.link(setX, "then", setY, "in");
    g.link(setY, "then", setZ, "in");
    g.link(self, "object", position, "object");
    g.link(position, "value", split, "vector");
    g.link(split, "x", setX, "value");
    g.link(split, "y", setY, "value");
    g.link(split, "z", setZ, "value");

    // On Update: y = baseY + sin(time * speed) * height.
    const int store = g.advanceTime(0, 4);
    const int time = g.get("time", 3, 5);
    const int speed = g.get("speed", 3, 6);
    const int angle = g.operate("multiply", 4, 5);
    const int wave = g.function("sin", 5, 5);
    const int height = g.get("height", 5, 6);
    const int swing = g.operate("multiply", 6, 5);
    const int baseY = g.get("baseY", 6, 6);
    const int lifted = g.operate("add", 7, 5);
    const int baseX = g.get("baseX", 7, 6);
    const int baseZ = g.get("baseZ", 7, 7);
    const int vector = g.node("math.make_vector", 8, 5);
    const int target = g.node("object.self", 8, 4);
    const int write = g.node("object.set_property", 9, 4, {{"component", "Transform"}, {"property", "position"}});
    g.link(time, "value", angle, "a");
    g.link(speed, "value", angle, "b");
    g.link(angle, "result", wave, "value");
    g.link(wave, "result", swing, "a");
    g.link(height, "value", swing, "b");
    g.link(baseY, "value", lifted, "a");
    g.link(swing, "result", lifted, "b");
    g.link(baseX, "value", vector, "x");
    g.link(lifted, "result", vector, "y");
    g.link(baseZ, "value", vector, "z");
    g.link(target, "object", write, "object");
    g.link(vector, "vector", write, "value");
    g.link(store, "then", write, "in");
    g.save(file);
}

// Breathes: the scale of the object swells and shrinks around `base`.
void pulse(const std::filesystem::path& file)
{
    GraphMaker g;
    g.variable("speed", 3.0);
    g.variable("amount", 0.25);
    g.variable("base", 1.0);
    g.variable("time", 0.0);

    const int store = g.advanceTime(0, 0);
    const int time = g.get("time", 3, 1);
    const int speed = g.get("speed", 3, 2);
    const int angle = g.operate("multiply", 4, 1);
    const int wave = g.function("sin", 5, 1);
    const int amount = g.get("amount", 5, 2);
    const int swing = g.operate("multiply", 6, 1);
    const int grown = g.operate("add", 7, 1, {{"a", 1.0}});
    const int base = g.get("base", 7, 2);
    const int size = g.operate("multiply", 8, 1);
    const int vector = g.node("math.make_vector", 9, 1);
    const int target = g.node("object.self", 9, 0);
    const int write = g.node("object.set_property", 10, 0, {{"component", "Transform"}, {"property", "scale"}});
    g.link(time, "value", angle, "a");
    g.link(speed, "value", angle, "b");
    g.link(angle, "result", wave, "value");
    g.link(wave, "result", swing, "a");
    g.link(amount, "value", swing, "b");
    g.link(swing, "result", grown, "b");
    g.link(grown, "result", size, "a");
    g.link(base, "value", size, "b");
    g.link(size, "result", vector, "x");
    g.link(size, "result", vector, "y");
    g.link(size, "result", vector, "z");
    g.link(target, "object", write, "object");
    g.link(vector, "vector", write, "value");
    g.link(store, "then", write, "in");
    g.save(file);
}

// Cycles the colour of the Light on the object: three sine waves, a third of a turn apart.
void rainbow(const std::filesystem::path& file)
{
    GraphMaker g;
    g.variable("speed", 1.5);
    g.variable("time", 0.0);

    const int store = g.advanceTime(0, 0);
    const int time = g.get("time", 3, 4);
    const int speed = g.get("speed", 3, 5);
    const int angle = g.operate("multiply", 4, 4);
    g.link(time, "value", angle, "a");
    g.link(speed, "value", angle, "b");

    const int vector = g.node("math.make_vector", 9, 1);
    const int target = g.node("object.self", 9, 0);
    const int write = g.node("object.set_property", 10, 0, {{"component", "Light"}, {"property", "color"}});
    const char* channels[] = {"x", "y", "z"};
    const double phases[] = {0.0, 2.094, 4.188};
    for (int channel = 0; channel < 3; ++channel)
    {
        const int row = channel * 2;
        const int shifted = g.operate("add", 5, row + 1, {{"b", phases[channel]}});
        const int wave = g.function("sin", 6, row + 1);
        const int half = g.operate("multiply", 7, row + 1, {{"b", 0.5}});
        const int lifted = g.operate("add", 8, row + 1, {{"b", 0.5}});
        g.link(angle, "result", shifted, "a");
        g.link(shifted, "result", wave, "value");
        g.link(wave, "result", half, "a");
        g.link(half, "result", lifted, "a");
        g.link(lifted, "result", vector, channels[channel]);
    }
    g.link(target, "object", write, "object");
    g.link(vector, "vector", write, "value");
    g.link(store, "then", write, "in");
    g.save(file);
}

// A pressure pad: while something stands in the trigger, the lamp is on.
void pad(const std::filesystem::path& file, const Assets& assets)
{
    GraphMaker g;
    const int enter = g.node("event.trigger_enter", 0, 0);
    const int lampOn = g.node("object.find", 1, 1, {{"name", "Pad Lamp"}});
    const int switchOn = g.node("object.set_active", 2, 0, {{"active", true}});
    const int click = g.node("audio.play_sound", 3, 0, {{"sound", assets.click.toString()}});
    g.link(enter, "then", switchOn, "in");
    g.link(lampOn, "object", switchOn, "object");
    g.link(switchOn, "then", click, "in");

    const int leave = g.node("event.trigger_exit", 0, 3);
    const int lampOff = g.node("object.find", 1, 4, {{"name", "Pad Lamp"}});
    const int switchOff = g.node("object.set_active", 2, 3, {{"active", false}});
    g.link(leave, "then", switchOff, "in");
    g.link(lampOff, "object", switchOff, "object");
    g.save(file);
}

// Counts the presses; the `needed`th one shows the star.
void secretButton(const std::filesystem::path& file, const Assets& assets)
{
    GraphMaker g;
    g.variable("needed", 3.0);
    g.variable("count", 0.0);

    const int interact = g.node("event.interact", 0, 0);
    const int count = g.get("count", 1, 1);
    const int sum = g.operate("add", 2, 1, {{"b", 1.0}});
    const int store = g.set("count", 3, 0);
    const int click = g.node("audio.play_sound", 4, 0, {{"sound", assets.click.toString()}});
    const int branch = g.node("flow.branch", 5, 0);
    const int again = g.get("count", 3, 2);
    const int needed = g.get("needed", 3, 3);
    const int reached = g.node("logic.compare", 4, 2, {{"operator", "equal"}});
    const int star = g.node("object.find", 6, 2, {{"name", "Star Visual"}});
    const int show = g.node("object.set_active", 7, 0, {{"active", true}});
    const int say = g.node("debug.print", 8, 0, {{"message", "The star of the Visual Lab appeared."}});
    g.link(interact, "then", store, "in");
    g.link(count, "value", sum, "a");
    g.link(sum, "result", store, "value");
    g.link(store, "then", click, "in");
    g.link(click, "then", branch, "in");
    g.link(again, "value", reached, "a");
    g.link(needed, "value", reached, "b");
    g.link(reached, "result", branch, "condition");
    g.link(branch, "true", show, "in");
    g.link(star, "object", show, "object");
    g.link(show, "then", say, "in");
    g.save(file);
}

} // namespace

void writeGraphs(const std::filesystem::path& project, const Assets& assets)
{
    const std::filesystem::path folder = project / "Scripts" / "Lua";
    bobbing(folder / "Bobbing.rmgraph");
    pulse(folder / "Pulse.rmgraph");
    rainbow(folder / "Rainbow.rmgraph");
    pad(folder / "Pad.rmgraph", assets);
    secretButton(folder / "SecretButton.rmgraph", assets);
}

} // namespace rm::showcase
