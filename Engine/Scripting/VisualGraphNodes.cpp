// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/VisualGraphNodes.cpp
//  Description: The list of visual script node kinds and the Lua each one writes.
// =====================================================================================================================

#include "Engine/Scripting/VisualGraphNodes.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace rm
{

namespace
{

// ---- Pins ---------------------------------------------------------------------------------------------------------

PinSpec flowPin(std::string name, std::string label = {})
{
    return PinSpec{.name = std::move(name), .label = std::move(label), .type = PinType::Flow};
}

PinSpec numberPin(std::string name, std::string label, double value)
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Number,
                   .fallback = PinFallback::Literal,
                   .literal = value};
}

PinSpec textPin(std::string name, std::string label, std::string value = {})
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Text,
                   .fallback = PinFallback::Literal,
                   .literal = std::move(value)};
}

PinSpec boolPin(std::string name, std::string label, bool value)
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Bool,
                   .fallback = PinFallback::Literal,
                   .literal = value};
}

// A value of any type that can be typed in (a number, text or true/false) when it has no link.
PinSpec anyPin(std::string name, std::string label)
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Any,
                   .fallback = PinFallback::Literal,
                   .literal = 0.0};
}

// An object; without a link it is nil, or the object that runs the script when `raw` says so.
PinSpec objectPin(std::string name, std::string label, std::string raw = "self.gameObject")
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Object,
                   .fallback = PinFallback::Raw,
                   .raw = std::move(raw)};
}

PinSpec vectorPin(std::string name, std::string label, std::string raw = "Vec3(0, 0, 0)")
{
    return PinSpec{.name = std::move(name),
                   .label = std::move(label),
                   .type = PinType::Vector,
                   .fallback = PinFallback::Raw,
                   .raw = std::move(raw)};
}

PinSpec outputPin(std::string name, std::string label, PinType type)
{
    return PinSpec{.name = std::move(name), .label = std::move(label), .type = type};
}

// ---- Settings -----------------------------------------------------------------------------------------------------

SettingSpec choice(std::string name, std::string label, std::vector<std::string> options)
{
    std::string first = options.front();
    return SettingSpec{.name = std::move(name),
                       .label = std::move(label),
                       .type = SettingType::Choice,
                       .options = std::move(options),
                       .fallback = std::move(first)};
}

SettingSpec textSetting(std::string name, std::string label, std::string fallback)
{
    return SettingSpec{
        .name = std::move(name), .label = std::move(label), .type = SettingType::Text, .fallback = std::move(fallback)};
}

SettingSpec variableSetting()
{
    return SettingSpec{.name = "variable", .label = "Variable", .type = SettingType::Variable};
}

// ---- Lua ----------------------------------------------------------------------------------------------------------

std::string operatorSymbol(std::string_view option)
{
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 12> kSymbols{{
        {"add", "+"},
        {"subtract", "-"},
        {"multiply", "*"},
        {"divide", "/"},
        {"modulo", "%"},
        {"power", "^"},
        {"equal", "=="},
        {"not_equal", "~="},
        {"less", "<"},
        {"less_equal", "<="},
        {"greater", ">"},
        {"greater_equal", ">="},
    }};
    const auto found = std::ranges::find(kSymbols, option, &std::pair<std::string_view, std::string_view>::first);
    return found != kSymbols.end() ? std::string(found->second) : std::string(option);
}

std::string binary(const NodeEmit& node, std::string_view a, std::string_view b)
{
    return "(" + std::string(a) + " " + operatorSymbol(node.setting("operator")) + " " + std::string(b) + ")";
}

std::string emitMath(const NodeEmit& node)
{
    const std::string_view option = node.setting("operator");
    if (option == "min" || option == "max")
    {
        return "math." + std::string(option) + "(" + node.in("a") + ", " + node.in("b") + ")";
    }
    return binary(node, node.in("a"), node.in("b"));
}

std::string emitMathFunction(const NodeEmit& node)
{
    const std::string_view option = node.setting("function");
    const std::string& value = node.in("value");
    if (option == "negate")
    {
        return "(-" + value + ")";
    }
    if (option == "round")
    {
        return "math.floor(" + value + " + 0.5)";
    }
    return "math." + std::string(option) + "(" + value + ")";
}

std::string emitRandom(const NodeEmit& node)
{
    return "(" + node.in("min") + " + math.random() * (" + node.in("max") + " - " + node.in("min") + "))";
}

std::string emitMakeVector(const NodeEmit& node)
{
    return "Vec3(" + node.in("x") + ", " + node.in("y") + ", " + node.in("z") + ")";
}

std::string emitBreakVector(const NodeEmit& node)
{
    return "(" + node.in("vector") + ")." + std::string(node.output);
}

std::string emitPassThrough(const NodeEmit& node)
{
    return node.in("value");
}

std::string emitCompare(const NodeEmit& node)
{
    return binary(node, node.in("a"), node.in("b"));
}

std::string emitLogic(const NodeEmit& node)
{
    return "(" + node.in("a") + " " + std::string(node.setting("operator")) + " " + node.in("b") + ")";
}

std::string emitNot(const NodeEmit& node)
{
    return "(not " + node.in("value") + ")";
}

std::string emitJoin(const NodeEmit& node)
{
    return "(_text(" + node.in("a") + ") .. _text(" + node.in("b") + "))";
}

std::string emitGetVariable(const NodeEmit& node)
{
    return "self.properties[" + node.setting("variable") + "]";
}

std::string emitSetVariable(const NodeEmit& node)
{
    return "self.properties[" + node.setting("variable") + "] = " + node.in("value");
}

std::string emitSelf(const NodeEmit& /*node*/)
{
    return "self.gameObject";
}

std::string emitPlayer(const NodeEmit& /*node*/)
{
    return "rm.player.get()";
}

std::string emitFind(const NodeEmit& node)
{
    return "rm.scene.find(" + node.in("name") + ")";
}

std::string emitIsValid(const NodeEmit& node)
{
    return "(" + node.in("object") + " ~= nil and (" + node.in("object") + "):isValid())";
}

std::string emitGetProperty(const NodeEmit& node)
{
    return "(" + node.in("object") + "):getProperty(" + node.setting("component") + ", " + node.setting("property") +
           ")";
}

std::string emitSetProperty(const NodeEmit& node)
{
    return "(" + node.in("object") + "):setProperty(" + node.setting("component") + ", " + node.setting("property") +
           ", " + node.in("value") + ")";
}

std::string emitClone(const NodeEmit& node)
{
    return node.slot + "copy = (" + node.in("object") + "):clone(" + node.in("position") + ")";
}

std::string emitDestroy(const NodeEmit& node)
{
    return "(" + node.in("object") + "):destroy()";
}

std::string emitSetActive(const NodeEmit& node)
{
    return "(" + node.in("object") + ").active = " + node.in("active");
}

std::string emitPlaySound(const NodeEmit& node)
{
    return "rm.audio.playOneShot(" + node.in("sound") + ", " + node.in("position") + ", " + node.in("volume") + ")";
}

std::string emitPlaySource(const NodeEmit& node)
{
    return "rm.audio.play(" + node.in("object") + ")";
}

std::string emitPrint(const NodeEmit& node)
{
    return "print(_text(" + node.in("message") + "))";
}

// ---- Kinds --------------------------------------------------------------------------------------------------------

NodeKind event(std::string id, std::string title, std::string help, std::string callback,
               std::vector<std::pair<std::string, PinSpec>> arguments = {})
{
    NodeKind kind{.id = std::move(id),
                  .title = std::move(title),
                  .category = "Events",
                  .help = std::move(help),
                  .role = NodeRole::Event,
                  .callback = std::move(callback)};
    kind.outputs.push_back(flowPin("then"));
    for (auto& [argument, pin] : arguments)
    {
        kind.arguments.push_back(std::move(argument));
        kind.outputs.push_back(std::move(pin));
    }
    return kind;
}

NodeKind control(std::string id, std::string title, std::string help, NodeRole role, std::vector<PinSpec> inputs,
                 std::vector<PinSpec> outputs)
{
    return NodeKind{.id = std::move(id),
                    .title = std::move(title),
                    .category = "Flow",
                    .help = std::move(help),
                    .role = role,
                    .inputs = std::move(inputs),
                    .outputs = std::move(outputs)};
}

NodeKind action(std::string id, std::string title, std::string category, std::string help, std::vector<PinSpec> inputs,
                std::vector<PinSpec> outputs, std::vector<SettingSpec> settings, std::string (*emit)(const NodeEmit&))
{
    NodeKind kind{.id = std::move(id),
                  .title = std::move(title),
                  .category = std::move(category),
                  .help = std::move(help),
                  .role = NodeRole::Action,
                  .settings = std::move(settings),
                  .emit = emit};
    kind.inputs.push_back(flowPin("in"));
    for (PinSpec& pin : inputs)
    {
        kind.inputs.push_back(std::move(pin));
    }
    kind.outputs.push_back(flowPin("then"));
    for (PinSpec& pin : outputs)
    {
        kind.outputs.push_back(std::move(pin));
    }
    return kind;
}

NodeKind pure(std::string id, std::string title, std::string category, std::string help, std::vector<PinSpec> inputs,
              std::vector<PinSpec> outputs, std::vector<SettingSpec> settings, std::string (*emit)(const NodeEmit&))
{
    return NodeKind{.id = std::move(id),
                    .title = std::move(title),
                    .category = std::move(category),
                    .help = std::move(help),
                    .role = NodeRole::Pure,
                    .inputs = std::move(inputs),
                    .outputs = std::move(outputs),
                    .settings = std::move(settings),
                    .emit = emit};
}

std::vector<NodeKind> buildKinds()
{
    std::vector<NodeKind> kinds;
    const PinType object = PinType::Object;

    kinds.push_back(
        event("event.start", "On Start", "Runs once when the object starts, before its first update.", "onStart"));
    kinds.push_back(event("event.update", "On Update", "Runs every frame.", "onUpdate",
                          {{"dt", outputPin("delta", "Seconds", PinType::Number)}}));
    kinds.push_back(
        event("event.click", "On Click", "Runs when the player clicks this object's interface button.", "onClick"));
    kinds.push_back(event("event.interact", "On Interact", "Runs when the player uses this object.", "onInteract",
                          {{"interactor", outputPin("interactor", "Interactor", object)}}));
    kinds.push_back(event("event.trigger_enter", "On Trigger Enter",
                          "Runs when something moves into this trigger, or when this body enters a trigger.",
                          "onTriggerEnter", {{"other", outputPin("other", "Other", object)}}));
    kinds.push_back(event("event.trigger_exit", "On Trigger Exit",
                          "Runs when something leaves this trigger, or when this body leaves a trigger.",
                          "onTriggerExit", {{"other", outputPin("other", "Other", object)}}));
    kinds.push_back(event("event.focus", "On Focus", "Runs when the player starts looking at this object.", "onFocus"));
    kinds.push_back(
        event("event.unfocus", "On Unfocus", "Runs when the player stops looking at this object.", "onUnfocus"));

    kinds.push_back(control("flow.branch", "Branch", "Goes on with True or False by the condition.", NodeRole::Branch,
                            {flowPin("in"), boolPin("condition", "Condition", false)},
                            {flowPin("true", "True"), flowPin("false", "False")}));
    kinds.push_back(control("flow.sequence", "Sequence", "Does Then 1, then Then 2, then Then 3.", NodeRole::Sequence,
                            {flowPin("in")},
                            {flowPin("then1", "Then 1"), flowPin("then2", "Then 2"), flowPin("then3", "Then 3")}));
    kinds.push_back(control(
        "flow.for", "For Loop", "Runs Body once for each whole number from First to Last, then Completed.",
        NodeRole::ForLoop, {flowPin("in"), numberPin("first", "First", 1.0), numberPin("last", "Last", 10.0)},
        {flowPin("body", "Body"), flowPin("completed", "Completed"), outputPin("index", "Index", PinType::Number)}));
    kinds.push_back(control("flow.while", "While Loop",
                            "Runs Body again and again while the condition holds, then Completed. A loop that never "
                            "ends is stopped after a quarter of a second with an error.",
                            NodeRole::WhileLoop, {flowPin("in"), boolPin("condition", "Condition", false)},
                            {flowPin("body", "Body"), flowPin("completed", "Completed")}));

    kinds.push_back(pure("var.get", "Get Variable", "Variables", "The value of a variable of the graph.", {},
                         {outputPin("value", "", PinType::Any)}, {variableSetting()}, emitGetVariable));
    kinds.push_back(action("var.set", "Set Variable", "Variables", "Gives a variable of the graph a new value.",
                           {anyPin("value", "Value")}, {}, {variableSetting()}, emitSetVariable));

    kinds.push_back(pure("value.number", "Number", "Math", "A number.", {numberPin("value", "", 0.0)},
                         {outputPin("value", "", PinType::Number)}, {}, emitPassThrough));
    kinds.push_back(pure("value.text", "Text", "Math", "A piece of text.", {textPin("value", "")},
                         {outputPin("value", "", PinType::Text)}, {}, emitPassThrough));
    kinds.push_back(pure("value.bool", "True / False", "Math", "True or false.", {boolPin("value", "", false)},
                         {outputPin("value", "", PinType::Bool)}, {}, emitPassThrough));
    kinds.push_back(pure(
        "math.operate", "Math", "Math", "Adds, subtracts, multiplies... two numbers or vectors.",
        {numberPin("a", "A", 0.0), numberPin("b", "B", 0.0)}, {outputPin("result", "Result", PinType::Number)},
        {choice("operator", "Operation", {"add", "subtract", "multiply", "divide", "modulo", "power", "min", "max"})},
        emitMath));
    kinds.push_back(
        pure("math.function", "Function", "Math", "Negate, absolute value, rounding, square root, sine...",
             {numberPin("value", "Value", 0.0)}, {outputPin("result", "Result", PinType::Number)},
             {choice("function", "Function", {"negate", "abs", "floor", "ceil", "round", "sqrt", "sin", "cos"})},
             emitMathFunction));
    kinds.push_back(pure("math.random", "Random", "Math", "A random number from Min up to Max, new at every use.",
                         {numberPin("min", "Min", 0.0), numberPin("max", "Max", 1.0)},
                         {outputPin("result", "Result", PinType::Number)}, {}, emitRandom));
    kinds.push_back(pure("math.make_vector", "Make Vector", "Math", "A vector (a position or direction) from x, y, z.",
                         {numberPin("x", "X", 0.0), numberPin("y", "Y", 0.0), numberPin("z", "Z", 0.0)},
                         {outputPin("vector", "Vector", PinType::Vector)}, {}, emitMakeVector));
    kinds.push_back(pure("math.break_vector", "Break Vector", "Math", "The x, y and z of a vector.",
                         {vectorPin("vector", "Vector")},
                         {outputPin("x", "X", PinType::Number), outputPin("y", "Y", PinType::Number),
                          outputPin("z", "Z", PinType::Number)},
                         {}, emitBreakVector));

    kinds.push_back(
        pure("logic.compare", "Compare", "Logic", "Compares two values.", {anyPin("a", "A"), anyPin("b", "B")},
             {outputPin("result", "Result", PinType::Bool)},
             {choice("operator", "Compare", {"equal", "not_equal", "less", "less_equal", "greater", "greater_equal"})},
             emitCompare));
    kinds.push_back(pure("logic.operate", "And / Or", "Logic", "True when both (And) or either (Or) is true.",
                         {boolPin("a", "A", false), boolPin("b", "B", false)},
                         {outputPin("result", "Result", PinType::Bool)},
                         {choice("operator", "Operation", {"and", "or"})}, emitLogic));
    kinds.push_back(pure("logic.not", "Not", "Logic", "True when the value is false, and the other way round.",
                         {boolPin("value", "Value", false)}, {outputPin("result", "Result", PinType::Bool)}, {},
                         emitNot));
    kinds.push_back(pure("text.join", "Join Text", "Logic", "Puts two values together as text.",
                         {textPin("a", "A"), textPin("b", "B")}, {outputPin("result", "Result", PinType::Text)}, {},
                         emitJoin));

    kinds.push_back(pure("object.self", "This Object", "Objects", "The object that runs this script.", {},
                         {outputPin("object", "Object", object)}, {}, emitSelf));
    kinds.push_back(pure("object.player", "Player", "Objects", "The player's object, or nothing without a player.", {},
                         {outputPin("object", "Object", object)}, {}, emitPlayer));
    kinds.push_back(pure("object.find", "Find Object", "Objects", "The first object with this name, or nothing.",
                         {textPin("name", "Name")}, {outputPin("object", "Object", object)}, {}, emitFind));
    kinds.push_back(
        pure("object.is_valid", "Is Valid", "Objects", "True when the object exists (it was found and not destroyed).",
             {objectPin("object", "Object", "nil")}, {outputPin("result", "Result", PinType::Bool)}, {}, emitIsValid));
    kinds.push_back(
        pure("object.get_property", "Get Property", "Objects",
             "Reads a property of one of the object's components, such as Transform and position.",
             {objectPin("object", "Object")}, {outputPin("value", "Value", PinType::Any)},
             {textSetting("component", "Component", "Transform"), textSetting("property", "Property", "position")},
             emitGetProperty));
    kinds.push_back(action(
        "object.set_property", "Set Property", "Objects", "Changes a property of one of the object's components.",
        {objectPin("object", "Object"), anyPin("value", "Value")}, {},
        {textSetting("component", "Component", "Transform"), textSetting("property", "Property", "position")},
        emitSetProperty));
    kinds.push_back(action("object.clone", "Clone Object", "Objects",
                           "Copies an object with its components and children and gives the copy. Keep a prepared "
                           "object switched off in the scene and clone it.",
                           {objectPin("object", "Object", "nil"), vectorPin("position", "Position", "nil")},
                           {outputPin("copy", "Copy", object)}, {}, emitClone));
    kinds.push_back(action("object.destroy", "Destroy Object", "Objects", "Removes the object from the scene.",
                           {objectPin("object", "Object")}, {}, {}, emitDestroy));
    kinds.push_back(action("object.set_active", "Set Active", "Objects", "Switches an object on or off.",
                           {objectPin("object", "Object"), boolPin("active", "Active", true)}, {}, {}, emitSetActive));

    kinds.push_back(action("audio.play_sound", "Play Sound", "Audio",
                           "Plays a sound once. The sound is its GUID as text, as an Audio Source's Sound property "
                           "shows it.",
                           {textPin("sound", "Sound"),
                            vectorPin("position", "Position", "self.gameObject:getTransform():worldPosition()"),
                            numberPin("volume", "Volume", 1.0)},
                           {}, {}, emitPlaySound));
    kinds.push_back(action("audio.play_source", "Play Audio Source", "Audio",
                           "Starts the Audio Source component of the object.", {objectPin("object", "Object")}, {}, {},
                           emitPlaySource));

    kinds.push_back(action("debug.print", "Print", "Debug", "Writes a message to the Console.",
                           {textPin("message", "Message")}, {}, {}, emitPrint));
    return kinds;
}

} // namespace

const PinSpec* NodeKind::findInput(std::string_view name) const
{
    const auto found = std::ranges::find(inputs, name, &PinSpec::name);
    return found != inputs.end() ? &*found : nullptr;
}

const PinSpec* NodeKind::findOutput(std::string_view name) const
{
    const auto found = std::ranges::find(outputs, name, &PinSpec::name);
    return found != outputs.end() ? &*found : nullptr;
}

const SettingSpec* NodeKind::findSetting(std::string_view name) const
{
    const auto found = std::ranges::find(settings, name, &SettingSpec::name);
    return found != settings.end() ? &*found : nullptr;
}

std::span<const NodeKind> nodeKinds()
{
    static const std::vector<NodeKind> kinds = buildKinds();
    return kinds;
}

const NodeKind* findNodeKind(std::string_view id)
{
    const std::span<const NodeKind> kinds = nodeKinds();
    const auto found = std::ranges::find(kinds, id, &NodeKind::id);
    return found != kinds.end() ? &*found : nullptr;
}

bool addNode(VisualGraph& graph, std::string_view kind, float x, float y, int32_t& id)
{
    const NodeKind* info = findNodeKind(kind);
    if (info == nullptr)
    {
        return false;
    }
    GraphNode node{.id = graph.unusedNodeId(), .kind = info->id, .x = x, .y = y};
    for (const SettingSpec& setting : info->settings)
    {
        node.values[setting.name] = setting.fallback;
    }
    id = node.id;
    graph.nodes.push_back(std::move(node));
    return true;
}

const GraphNode* VisualGraph::findNode(int32_t id) const
{
    const auto found = std::ranges::find(nodes, id, &GraphNode::id);
    return found != nodes.end() ? &*found : nullptr;
}

GraphNode* VisualGraph::findNode(int32_t id)
{
    const auto found = std::ranges::find(nodes, id, &GraphNode::id);
    return found != nodes.end() ? &*found : nullptr;
}

int32_t VisualGraph::unusedNodeId() const
{
    int32_t highest = 0;
    for (const GraphNode& node : nodes)
    {
        highest = std::max(highest, node.id);
    }
    return highest + 1;
}

} // namespace rm
