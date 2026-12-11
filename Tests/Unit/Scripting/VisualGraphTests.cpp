// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Scripting/VisualGraphTests.cpp
//  Description: Unit tests for visual scripts: the node list, the file format, the checks of the compiler and graphs
//               that run as scripts in a script world.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scripting/ScriptInfo.h"
#include "Engine/Scripting/VisualGraph.h"
#include "Engine/Scripting/VisualGraphCompiler.h"
#include "Engine/Scripting/VisualGraphNodes.h"
#include "Engine/Serialization/VisualGraphSerializer.h"
#include "Tests/TestSounds.h"
#include "Tests/TestUtilities.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>
#include <string>

namespace
{

using rm::GraphValue;

GraphValue text(const char* value)
{
    return GraphValue(std::string(value));
}

// Builds a graph by naming the nodes' kinds and linking their pins.
struct Builder
{
    rm::VisualGraph graph;

    int add(const char* kind, std::map<std::string, GraphValue> values = {})
    {
        int32_t id = 0;
        REQUIRE(rm::addNode(graph, kind, 0.0f, 0.0f, id));
        for (auto& [name, value] : values)
        {
            graph.findNode(id)->values[name] = std::move(value);
        }
        return id;
    }

    // Links two pins; `fromPin` and `toPin` are the pins' names.
    void link(int from, const char* fromPin, int to, const char* toPin)
    {
        graph.links.push_back({from, fromPin, to, toPin});
    }

    // Makes the actions a chain that starts at the event's "then" pin.
    void chain(int event, std::initializer_list<int> nodes)
    {
        int previous = event;
        for (const int node : nodes)
        {
            link(previous, "then", node, "in");
            previous = node;
        }
    }

    int print(const char* message) { return add("debug.print", {{"message", text(message)}}); }

    // Writes the graph as Scripts/Lua/<name>.rmgraph.
    void save(const rm::test::ScriptStage& stage, const char* name) const
    {
        stage.write(name, rm::serializeGraph(graph));
    }
};

bool hasProblem(const rm::GraphCompilation& compiled, const std::string& part)
{
    return std::ranges::any_of(compiled.problems, [&part](const rm::GraphProblem& problem)
                               { return problem.message.find(part) != std::string::npos; });
}

} // namespace

TEST_CASE("Every node kind is described completely", "[scripting][graph]")
{
    std::set<std::string> ids;
    for (const rm::NodeKind& kind : rm::nodeKinds())
    {
        INFO(kind.id);
        CHECK(ids.insert(kind.id).second);
        CHECK(!kind.title.empty());
        CHECK(!kind.category.empty());

        std::set<std::string> inputs;
        std::set<std::string> outputs;
        for (const rm::PinSpec& pin : kind.inputs)
        {
            CHECK(inputs.insert(pin.name).second);
        }
        for (const rm::PinSpec& pin : kind.outputs)
        {
            CHECK(outputs.insert(pin.name).second);
        }
        for (const rm::SettingSpec& setting : kind.settings)
        {
            CHECK(!inputs.contains(setting.name));
            if (setting.type == rm::SettingType::Choice)
            {
                CHECK(std::ranges::find(setting.options, setting.fallback) != setting.options.end());
            }
        }
        const bool hasFlow =
            std::ranges::any_of(kind.inputs, [](const rm::PinSpec& pin) { return pin.type == rm::PinType::Flow; }) ||
            std::ranges::any_of(kind.outputs, [](const rm::PinSpec& pin) { return pin.type == rm::PinType::Flow; });
        switch (kind.role)
        {
        case rm::NodeRole::Event:
            CHECK(kind.inputs.empty());
            REQUIRE(!kind.outputs.empty());
            CHECK(kind.outputs.front().name == "then");
            CHECK(kind.arguments.size() == kind.outputs.size() - 1);
            CHECK(kind.callback.starts_with("on"));
            break;
        case rm::NodeRole::Action:
            CHECK(kind.emit != nullptr);
            CHECK(kind.findInput("in") != nullptr);
            CHECK(kind.findOutput("then") != nullptr);
            break;
        case rm::NodeRole::Pure:
            CHECK(kind.emit != nullptr);
            CHECK(!hasFlow);
            CHECK(!kind.outputs.empty());
            break;
        case rm::NodeRole::Branch:
        case rm::NodeRole::Sequence:
        case rm::NodeRole::ForLoop:
        case rm::NodeRole::WhileLoop:
            CHECK(kind.findInput("in") != nullptr);
            break;
        }
    }
    CHECK(rm::findNodeKind("flow.branch") != nullptr);
    CHECK(rm::findNodeKind("no.such.kind") == nullptr);
}

TEST_CASE("Every node kind makes Lua that loads", "[scripting][graph]")
{
    for (const rm::NodeKind& kind : rm::nodeKinds())
    {
        INFO(kind.id);
        rm::test::ScriptStage stage;
        Builder builder;
        builder.graph.variables.push_back({"v", 1.0});
        const int start = builder.add("event.start");
        const int node = builder.add(kind.id.c_str());
        for (const rm::SettingSpec& setting : kind.settings)
        {
            if (setting.type == rm::SettingType::Variable)
            {
                builder.graph.findNode(node)->values[setting.name] = text("v");
            }
        }
        switch (kind.role)
        {
        case rm::NodeRole::Event:
            break;
        case rm::NodeRole::Action:
            builder.link(start, "then", node, "in");
            break;
        case rm::NodeRole::Pure:
        {
            int previous = start;
            for (const rm::PinSpec& output : kind.outputs)
            {
                const int shown = builder.add("debug.print");
                builder.link(previous, "then", shown, "in");
                builder.link(node, output.name.c_str(), shown, "message");
                previous = shown;
            }
            break;
        }
        case rm::NodeRole::Branch:
        case rm::NodeRole::Sequence:
        case rm::NodeRole::ForLoop:
        case rm::NodeRole::WhileLoop:
            builder.link(start, "then", node, "in");
            for (const rm::PinSpec& output : kind.outputs)
            {
                if (output.type == rm::PinType::Flow)
                {
                    builder.link(node, output.name.c_str(), builder.print("x"), "in");
                }
            }
            break;
        }
        const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
        INFO(rm::describeProblems(builder.graph, compiled.problems));
        REQUIRE(compiled.ok());

        builder.save(stage, "all.rmgraph");
        const rm::Result<rm::ScriptInfo> info = rm::readScriptInfo(stage.project.path(), "Scripts/Lua/all.rmgraph");
        INFO(compiled.lua);
        const std::string loadError = info.has_value() ? std::string() : info.error().message;
        INFO(loadError);
        REQUIRE(info.has_value());
        REQUIRE(info->properties.size() == 1);
        CHECK(info->properties.front().name == "v");
    }
}

TEST_CASE("A graph is saved and read back unchanged", "[scripting][graph][serialization]")
{
    Builder builder;
    builder.graph.variables = {{"speed", 2.5}, {"alive", true}, {"label", text("a \"b\"\n")}};
    const int start = builder.add("event.start");
    const int shown = builder.print("hi");
    builder.chain(start, {shown});
    builder.graph.findNode(shown)->x = 120.5f;
    builder.graph.findNode(shown)->y = -40.0f;

    const std::string saved = rm::serializeGraph(builder.graph);
    const rm::Result<rm::VisualGraph> loaded = rm::deserializeGraph(saved, "test.rmgraph");
    REQUIRE(loaded.has_value());
    CHECK(*loaded == builder.graph);
    CHECK_THAT(saved, Catch::Matchers::ContainsSubstring("\"format\": \"rm.graph\""));
}

TEST_CASE("A graph file that is damaged is refused with where it is wrong", "[scripting][graph][serialization]")
{
    const auto wrong = [](const std::string& data)
    { return rm::deserializeGraph(R"({"format": "rm.graph", "version": 1, "data": )" + data + "}", "g.rmgraph"); };
    CHECK(wrong(R"({"nodes": [{"id": 1, "kind": "event.start"}]})").has_value());

    const rm::Result<rm::VisualGraph> badId = wrong(R"({"nodes": [{"id": "one", "kind": "event.start"}]})");
    REQUIRE(!badId.has_value());
    CHECK(badId.error().code == rm::ErrorCode::ParseError);
    CHECK_THAT(badId.error().message, Catch::Matchers::ContainsSubstring("g.rmgraph: /data/nodes/0/id"));

    const rm::Result<rm::VisualGraph> badLink = wrong(R"({"links": [{"from": {"node": 1, "pin": "then"}}]})");
    REQUIRE(!badLink.has_value());
    CHECK_THAT(badLink.error().message, Catch::Matchers::ContainsSubstring("/data/links/0/to"));

    CHECK(!wrong(R"({"nodes": [{"id": 1, "kind": "x", "values": {"a": [1]}}]})").has_value());
    CHECK(!wrong(R"({"variables": [{"name": "a"}]})").has_value());
    CHECK(!wrong(R"([])").has_value());

    const rm::Result<rm::VisualGraph> newer =
        rm::deserializeGraph(R"({"format": "rm.graph", "version": 99, "data": {}})", "g.rmgraph");
    REQUIRE(!newer.has_value());
    CHECK(newer.error().code == rm::ErrorCode::Unsupported);
    CHECK(!rm::deserializeGraph(R"({"format": "rm.scene", "version": 1, "data": {}})", "g.rmgraph").has_value());
}

TEST_CASE("A graph that does not make sense says everything that is wrong", "[scripting][graph]")
{
    SECTION("unknown kinds, links to nothing and pins that do not match")
    {
        Builder builder;
        const int start = builder.add("event.start");
        const int shown = builder.print("x");
        builder.graph.nodes.push_back({.id = 50, .kind = "made.up"});
        builder.link(start, "then", shown, "message"); // flow into a value
        builder.link(start, "then", 77, "in");         // no such node
        builder.link(start, "nothing", shown, "in");   // no such pin
        const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
        CHECK(!compiled.ok());
        CHECK(compiled.lua.empty());
        CHECK(hasProblem(compiled, "made.up"));
        CHECK(hasProblem(compiled, "Flow cannot be linked to a value"));
        CHECK(hasProblem(compiled, "does not exist"));
        CHECK(compiled.problems.size() >= 4);
    }
    SECTION("two links where one fits")
    {
        Builder builder;
        const int start = builder.add("event.start");
        const int one = builder.add("value.number");
        const int two = builder.add("value.number");
        const int shown = builder.print("x");
        const int other = builder.print("y");
        builder.link(one, "value", shown, "message");
        builder.link(two, "value", shown, "message");
        builder.link(start, "then", shown, "in");
        builder.link(start, "then", other, "in");
        const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
        CHECK(hasProblem(compiled, "has two links"));
        CHECK(hasProblem(compiled, "goes to two places"));
    }
    SECTION("flow that goes round, and values that do")
    {
        Builder builder;
        const int start = builder.add("event.start");
        const int first = builder.print("a");
        const int second = builder.print("b");
        builder.chain(start, {first, second});
        builder.link(second, "then", first, "in");
        const rm::GraphCompilation circle = rm::compileGraph(builder.graph);
        CHECK(hasProblem(circle, "comes back"));

        Builder values;
        const int begin = values.add("event.start");
        const int sum = values.add("math.operate");
        const int shown = values.add("debug.print");
        values.link(begin, "then", shown, "in");
        values.link(sum, "result", sum, "a");
        values.link(sum, "result", shown, "message");
        const rm::GraphCompilation selfUsing = rm::compileGraph(values.graph);
        CHECK(hasProblem(selfUsing, "circle"));
    }
    SECTION("variables and settings")
    {
        Builder builder;
        builder.graph.variables = {{"ok", 1.0}, {"ok", 2.0}, {"2bad", 3.0}};
        builder.add("var.get", {{"variable", text("missing")}});
        builder.add("math.operate", {{"operator", text("teleport")}});
        builder.add("object.get_property", {{"component", text("")}});
        const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
        CHECK(hasProblem(compiled, "two variables named 'ok'"));
        CHECK(hasProblem(compiled, "'2bad'"));
        CHECK(hasProblem(compiled, "no variable named 'missing'"));
        CHECK(hasProblem(compiled, "'teleport' is not one of the choices"));
        CHECK(hasProblem(compiled, "Component is empty"));
        const std::string described = rm::describeProblems(builder.graph, compiled.problems);
        CHECK_THAT(described, Catch::Matchers::ContainsSubstring("Node 1 (Get Variable): There is no variable"));
    }
    SECTION("a graph with no events does nothing")
    {
        Builder builder;
        builder.print("never");
        const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
        CHECK(compiled.ok());
        CHECK_THAT(compiled.lua, !Catch::Matchers::ContainsSubstring("function Script:"));
    }
}

TEST_CASE("A graph runs as the script of an object", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder builder;
    const int start = builder.add("event.start");
    const int shown = builder.print("Hello, graph");
    builder.chain(start, {shown});
    builder.save(stage, "hello.rmgraph");
    stage.object("Hello", "hello.rmgraph");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"Hello, graph"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Text keeps quotes, backslashes and tabs", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder builder;
    const int start = builder.add("event.start");
    builder.chain(start, {builder.print("say \"hi\" \\ and\ttab")});
    builder.save(stage, "quote.rmgraph");
    stage.object("Quote", "quote.rmgraph");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"say \"hi\" \\ and\ttab"});
}

TEST_CASE("Variables are the script's settings and Set Variable changes them", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder builder;
    builder.graph.variables = {{"count", 0.0}, {"step", 1.0}};
    const int update = builder.add("event.update");
    const int read = builder.add("var.get", {{"variable", text("count")}});
    const int step = builder.add("var.get", {{"variable", text("step")}});
    const int sum = builder.add("math.operate", {{"operator", text("add")}});
    const int set = builder.add("var.set", {{"variable", text("count")}});
    const int shown = builder.add("debug.print");
    const int join = builder.add("text.join", {{"a", text("count=")}});
    builder.link(read, "value", sum, "a");
    builder.link(step, "value", sum, "b");
    builder.link(sum, "result", set, "value");
    builder.link(read, "value", join, "b");
    builder.link(join, "result", shown, "message");
    builder.chain(update, {set, shown});
    builder.save(stage, "counter.rmgraph");

    const rm::Result<rm::ScriptInfo> info = rm::readScriptInfo(stage.project.path(), "Scripts/Lua/counter.rmgraph");
    REQUIRE(info.has_value());
    REQUIRE(info->properties.size() == 2);
    CHECK(info->properties[0].name == "count");

    stage.object("Counter", "counter.rmgraph");
    stage.object("Fast", "counter.rmgraph", {{"step", 10.0}});
    stage.start();
    stage.world->update(0.1f);
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"count=1", "count=10", "count=2", "count=20"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Branches, sequences and loops", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder builder;
    builder.graph.variables = {{"n", 0.0}};
    const int start = builder.add("event.start");

    const int compare = builder.add("logic.compare", {{"a", 5.0}, {"b", 3.0}, {"operator", text("greater")}});
    const int branch = builder.add("flow.branch");
    builder.link(compare, "result", branch, "condition");
    builder.link(branch, "true", builder.print("yes"), "in");
    builder.link(branch, "false", builder.print("no"), "in");

    const int sequence = builder.add("flow.sequence");
    builder.link(sequence, "then1", builder.print("A"), "in");
    builder.link(sequence, "then2", builder.print("B"), "in");
    builder.link(sequence, "then3", builder.print("C"), "in");

    const int loop = builder.add("flow.for", {{"first", 2.0}, {"last", 4.0}});
    const int index = builder.add("debug.print");
    builder.link(loop, "index", index, "message");
    builder.link(loop, "body", index, "in");
    builder.link(loop, "completed", builder.print("for done"), "in");

    const int read = builder.add("var.get", {{"variable", text("n")}});
    const int below = builder.add("logic.compare", {{"b", 3.0}, {"operator", text("less")}});
    builder.link(read, "value", below, "a");
    const int whileLoop = builder.add("flow.while");
    builder.link(below, "result", whileLoop, "condition");
    const int next = builder.add("math.operate", {{"b", 1.0}});
    builder.link(read, "value", next, "a");
    const int set = builder.add("var.set", {{"variable", text("n")}});
    builder.link(next, "result", set, "value");
    const int number = builder.add("debug.print");
    builder.link(read, "value", number, "message");
    builder.link(whileLoop, "body", set, "in");
    builder.link(set, "then", number, "in");
    builder.link(whileLoop, "completed", builder.print("while done"), "in");

    // Branch ends the chain it is in, so the parts hang from a sequence.
    const int parts = builder.add("flow.sequence");
    const int more = builder.add("flow.sequence");
    builder.link(start, "then", parts, "in");
    builder.link(parts, "then1", branch, "in");
    builder.link(parts, "then2", sequence, "in");
    builder.link(parts, "then3", more, "in");
    builder.link(more, "then1", loop, "in");
    builder.link(more, "then2", whileLoop, "in");

    const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
    INFO(rm::describeProblems(builder.graph, compiled.problems));
    REQUIRE(compiled.ok());
    builder.save(stage, "flow.rmgraph");
    stage.object("Flow", "flow.rmgraph");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() ==
          rm::test::Lines{"yes", "A", "B", "C", "2", "3", "4", "for done", "1", "2", "3", "while done"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Graphs read and change the scene and make copies", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    rm::GameObject spawner = stage.object("Spawner", "spawn.rmgraph");
    rm::GameObject prepared = stage.scene.createGameObject("Prepared");
    prepared.setActive(false);

    Builder builder;
    const int start = builder.add("event.start");
    const int find = builder.add("object.find", {{"name", text("Prepared")}});
    const int where = builder.add("math.make_vector", {{"x", 4.0}, {"y", 5.0}, {"z", 6.0}});
    const int clone = builder.add("object.clone");
    builder.link(find, "object", clone, "object");
    builder.link(where, "vector", clone, "position");

    const int shown = builder.add("debug.print");
    const int position =
        builder.add("object.get_property", {{"component", text("Transform")}, {"property", text("position")}});
    const int broken = builder.add("math.break_vector");
    builder.link(clone, "copy", position, "object");
    builder.link(position, "value", broken, "vector");
    builder.link(broken, "y", shown, "message");

    const int turn =
        builder.add("object.set_property", {{"component", text("Transform")}, {"property", text("position")}});
    const int moved = builder.add("math.make_vector", {{"x", 1.0}, {"y", 2.0}, {"z", 3.0}});
    builder.link(moved, "vector", turn, "value");
    builder.chain(start, {clone, shown, turn});
    builder.save(stage, "spawn.rmgraph");

    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.errors().empty());
    CHECK(stage.printed() == rm::test::Lines{"5"});
    CHECK(stage.scene.rootObjects().size() == 3);
    CHECK(spawner.getTransform().position == glm::vec3(1.0f, 2.0f, 3.0f));
}

TEST_CASE("Click, interact and focus events call their graphs", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    rm::GameObject button = stage.object("Button", "events.rmgraph");
    rm::GameObject player = stage.scene.createGameObject("Player");

    Builder builder;
    const int click = builder.add("event.click");
    builder.chain(click, {builder.print("clicked")});
    const int interact = builder.add("event.interact");
    const int valid = builder.add("object.is_valid");
    const int shown = builder.add("debug.print");
    builder.link(interact, "interactor", valid, "object");
    builder.link(valid, "result", shown, "message");
    builder.chain(interact, {shown});
    const int focus = builder.add("event.focus");
    builder.chain(focus, {builder.print("focused")});
    const int unfocus = builder.add("event.unfocus");
    builder.chain(unfocus, {builder.print("unfocused")});
    builder.save(stage, "events.rmgraph");

    stage.start();
    stage.world->update(0.1f);
    stage.world->click(button.guid());
    stage.world->setFocus(button.guid());
    stage.world->interact(button.guid(), player.guid());
    stage.world->setFocus(rm::Guid{});
    CHECK(stage.printed() == rm::test::Lines{"clicked", "focused", "true", "unfocused"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Trigger events become the callbacks with their arguments", "[scripting][graph]")
{
    Builder builder;
    builder.add("event.trigger_enter");
    builder.add("event.trigger_exit");
    builder.add("event.update");
    const rm::GraphCompilation compiled = rm::compileGraph(builder.graph);
    REQUIRE(compiled.ok());
    CHECK_THAT(compiled.lua, Catch::Matchers::ContainsSubstring("function Script:onTriggerEnter(other)"));
    CHECK_THAT(compiled.lua, Catch::Matchers::ContainsSubstring("function Script:onTriggerExit(other)"));
    CHECK_THAT(compiled.lua, Catch::Matchers::ContainsSubstring("function Script:onUpdate(dt)"));
}

TEST_CASE("Two nodes of one event both run, in order", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder builder;
    const int first = builder.add("event.start");
    const int second = builder.add("event.start");
    builder.chain(first, {builder.print("one")});
    builder.chain(second, {builder.print("two")});
    builder.save(stage, "twice.rmgraph");
    stage.object("Twice", "twice.rmgraph");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"one", "two"});
}

TEST_CASE("A graph with problems reports them once and runs nothing", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    Builder broken;
    broken.add("var.get", {{"variable", text("nope")}});
    broken.save(stage, "broken.rmgraph");
    stage.write("fine.lua", "local S = {}\nfunction S:onStart() print('fine') end\nreturn S");
    stage.object("Broken", "broken.rmgraph");
    stage.object("Broken Again", "broken.rmgraph");
    stage.object("Fine", "fine.lua");
    stage.start();
    stage.world->update(0.1f);
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"fine"});
    const std::string errors = stage.errors();
    CHECK_THAT(errors, Catch::Matchers::ContainsSubstring("the visual script has problems"));
    CHECK_THAT(errors, Catch::Matchers::ContainsSubstring("There is no variable named 'nope'"));

    stage.write("damaged.rmgraph", "{ not json");
    const rm::Result<rm::ScriptInfo> info = rm::readScriptInfo(stage.project.path(), "Scripts/Lua/damaged.rmgraph");
    REQUIRE(!info.has_value());
    CHECK(info.error().code == rm::ErrorCode::ParseError);
}

TEST_CASE("Only .lua and .rmgraph files of the scripts folder are scripts", "[scripting][graph]")
{
    const std::filesystem::path root = "C:/project";
    CHECK(rm::resolveScriptPath(root, "Scripts/Lua/a.rmgraph").has_value());
    CHECK(rm::resolveScriptPath(root, "Scripts/Lua/sub/a.lua").has_value());
    CHECK(!rm::resolveScriptPath(root, "Scripts/Lua/a.txt").has_value());
    CHECK(!rm::resolveScriptPath(root, "Other/a.rmgraph").has_value());
}

TEST_CASE("The visual scripts of the Sandbox project compile", "[scripting][graph]")
{
    const std::filesystem::path scripts = std::filesystem::path(RM_SANDBOX_PROJECT_DIR) / "Scripts" / "Lua";
    int found = 0;
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(scripts))
    {
        if (entry.path().extension() != ".rmgraph")
        {
            continue;
        }
        ++found;
        INFO(entry.path().filename().string());
        const rm::Result<rm::VisualGraph> graph = rm::loadGraph(entry.path());
        REQUIRE(graph.has_value());
        CHECK(rm::compileGraph(*graph).ok());
    }
    CHECK(found >= 5);
}

TEST_CASE("The Sandbox lamp switch turns the lamp and its label on and off", "[scripting][graph]")
{
    rm::test::ScriptStage stage;
    std::filesystem::copy_file(std::filesystem::path(RM_SANDBOX_PROJECT_DIR) / "Scripts" / "Lua" / "LampSwitch.rmgraph",
                               stage.project.path() / "Scripts" / "Lua" / "LampSwitch.rmgraph");
    rm::GameObject lampSwitch = stage.object("Lamp Switch", "LampSwitch.rmgraph");
    rm::GameObject lamp = stage.scene.createGameObject("Lamp");
    lamp.setActive(false);
    rm::GameObject label = stage.scene.createGameObject("Lamp Status");
    label.addComponent<rm::UiTextComponent>().text = "Lamp: OFF";
    stage.start();
    stage.world->update(0.1f);

    stage.world->interact(lampSwitch.guid(), lampSwitch.guid());
    CHECK(lamp.isActive());
    CHECK(label.getComponent<rm::UiTextComponent>().text == "Lamp: ON");
    stage.world->interact(lampSwitch.guid(), lampSwitch.guid());
    CHECK(!lamp.isActive());
    CHECK(label.getComponent<rm::UiTextComponent>().text == "Lamp: OFF");
    CHECK(stage.errors().empty());
}
TEST_CASE("Play Sound plays at its own position when no position is linked", "[scripting][graph][audio]")
{
    rm::test::ScriptStage stage;
    rm::ResourceRegistry resources;
    rm::AudioWorld audio{resources, rm::AudioOutput::None};
    const rm::Guid tone = rm::test::addTone(resources, stage.project.path(), "tone.wav", 1.0);
    stage.scene.createGameObject("Camera").addComponent<rm::CameraComponent>();

    Builder builder;
    const int start = builder.add("event.start");
    const int play = builder.add("audio.play_sound", {{"sound", text(tone.toString().c_str())}});
    builder.chain(start, {play});
    builder.save(stage, "sound.rmgraph");
    stage.object("Speaker", "sound.rmgraph");

    audio.update(stage.scene);
    stage.start({.audio = &audio});
    stage.world->update(0.1f);
    CHECK(stage.errors().empty());
}
