// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/VisualGraphCompiler.cpp
//  Description: Implementation of the visual script compiler.
// =====================================================================================================================

#include "Engine/Scripting/VisualGraphCompiler.h"

#include "Engine/Scripting/VisualGraphNodes.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <format>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>

namespace rm
{

namespace
{

// How many statements a script may have after chains that meet again are written out for each way in.
constexpr int kMaxStatements = 4000;

bool isIdentifier(const std::string& name)
{
    return !name.empty() && std::isdigit(static_cast<unsigned char>(name.front())) == 0 &&
           std::ranges::all_of(name, [](unsigned char c) { return std::isalnum(c) != 0 || c == '_'; });
}

std::string quote(const std::string& text)
{
    std::string result = "\"";
    for (const char character : text)
    {
        const auto byte = static_cast<unsigned char>(character);
        switch (character)
        {
        case '\\':
            result += "\\\\";
            break;
        case '"':
            result += "\\\"";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\r':
            result += "\\r";
            break;
        case '\t':
            result += "\\t";
            break;
        default:
            if (byte < 0x20 || byte == 0x7f)
            {
                result += std::format("\\{:03}", static_cast<int>(byte));
            }
            else
            {
                result += character;
            }
            break;
        }
    }
    result += '"';
    return result;
}

class Compiler
{
public:
    explicit Compiler(const VisualGraph& graph)
        : m_graph(graph)
    {
    }

    GraphCompilation run()
    {
        validate();
        if (!m_problems.empty())
        {
            return {{}, std::move(m_problems)};
        }
        write();
        if (!m_problems.empty())
        {
            return {{}, std::move(m_problems)};
        }
        std::string text;
        for (const std::string& line : m_lines)
        {
            text += line + "\n";
        }
        return {std::move(text), {}};
    }

private:
    using Pin = std::pair<int32_t, std::string>;

    void problem(int32_t node, std::string message) { m_problems.push_back({node, std::move(message)}); }

    [[nodiscard]] std::string literal(const GraphValue& value, int32_t node)
    {
        if (const bool* flag = std::get_if<bool>(&value))
        {
            return *flag ? "true" : "false";
        }
        if (const double* number = std::get_if<double>(&value))
        {
            if (!std::isfinite(*number))
            {
                problem(node, "a number is not finite");
                return "0";
            }
            const std::string text = std::fabs(*number) < 1.0e15 && *number == std::floor(*number)
                                         ? std::format("{}", static_cast<int64_t>(*number))
                                         : std::format("{}", *number);
            return *number < 0.0 ? "(" + text + ")" : text;
        }
        return quote(std::get<std::string>(value));
    }

    // ---- Checking -----------------------------------------------------------------------------------------------

    void validate()
    {
        std::set<std::string> names;
        for (const GraphVariable& variable : m_graph.variables)
        {
            if (!isIdentifier(variable.name))
            {
                problem(0, std::format("The variable '{}' needs a name of letters, digits and '_' that does not start "
                                       "with a digit",
                                       variable.name));
            }
            else if (!names.insert(variable.name).second)
            {
                problem(0, std::format("There are two variables named '{}'", variable.name));
            }
        }
        for (const GraphNode& node : m_graph.nodes)
        {
            validateNode(node);
        }
        for (const GraphLink& link : m_graph.links)
        {
            validateLink(link);
        }
    }

    void validateNode(const GraphNode& node)
    {
        if (node.id < 1 || !m_ids.insert(node.id).second)
        {
            problem(0, std::format("Node id {} is not unique or is below 1", node.id));
            return;
        }
        const NodeKind* kind = findNodeKind(node.kind);
        if (kind == nullptr)
        {
            problem(node.id, std::format("The node kind '{}' does not exist", node.kind));
            return;
        }
        std::unordered_map<std::string, std::string> settings;
        for (const SettingSpec& setting : kind->settings)
        {
            const auto given = node.values.find(setting.name);
            const std::string value = given != node.values.end() && std::holds_alternative<std::string>(given->second)
                                          ? std::get<std::string>(given->second)
                                          : setting.fallback;
            switch (setting.type)
            {
            case SettingType::Choice:
                if (std::ranges::find(setting.options, value) == setting.options.end())
                {
                    problem(node.id, std::format("{} '{}' is not one of the choices", setting.label, value));
                }
                settings[setting.name] = value;
                break;
            case SettingType::Text:
                if (value.empty())
                {
                    problem(node.id, std::format("{} is empty", setting.label));
                }
                settings[setting.name] = quote(value);
                break;
            case SettingType::Variable:
                if (std::ranges::none_of(m_graph.variables,
                                         [&value](const GraphVariable& variable) { return variable.name == value; }))
                {
                    problem(node.id, value.empty() ? std::string("Pick a variable")
                                                   : std::format("There is no variable named '{}'", value));
                }
                settings[setting.name] = quote(value);
                break;
            }
        }
        m_settings[node.id] = std::move(settings);
        m_kinds[node.id] = kind;
    }

    void validateLink(const GraphLink& link)
    {
        const NodeKind* from = kindOf(link.fromNode);
        const NodeKind* to = kindOf(link.toNode);
        if (from == nullptr || to == nullptr)
        {
            if (m_ids.contains(link.fromNode) && m_ids.contains(link.toNode))
            {
                return; // the unknown kind was reported
            }
            problem(0, std::format("A link joins node {} and node {}, and one of them does not exist", link.fromNode,
                                   link.toNode));
            return;
        }
        const PinSpec* output = from->findOutput(link.fromPin);
        const PinSpec* input = to->findInput(link.toPin);
        if (output == nullptr || input == nullptr)
        {
            problem(link.toNode,
                    std::format("A link joins '{}' of node {} ({}) and '{}' of node {} ({}), and one of "
                                "the pins does not exist",
                                link.fromPin, link.fromNode, from->title, link.toPin, link.toNode, to->title));
            return;
        }
        if ((output->type == PinType::Flow) != (input->type == PinType::Flow))
        {
            problem(link.toNode, std::format("Flow cannot be linked to a value ({} of node {} to {} of node {})",
                                             link.fromPin, link.fromNode, link.toPin, link.toNode));
            return;
        }
        if (output->type == PinType::Flow)
        {
            if (!m_flowOut.emplace(Pin{link.fromNode, link.fromPin}, link.toNode).second)
            {
                problem(link.fromNode, std::format("{} of {} goes to two places; use a Sequence node to do both",
                                                   output->label.empty() ? output->name : output->label, from->title));
            }
        }
        else if (!m_valueIn.emplace(Pin{link.toNode, link.toPin}, &link).second)
        {
            problem(link.toNode, std::format("{} of {} has two links",
                                             input->label.empty() ? input->name : input->label, to->title));
        }
    }

    // ---- Writing ------------------------------------------------------------------------------------------------

    [[nodiscard]] const NodeKind* kindOf(int32_t id) const
    {
        const auto found = m_kinds.find(id);
        return found != m_kinds.end() ? found->second : nullptr;
    }

    void add(int indent, const std::string& text) { m_lines.push_back(std::string(indent * 4U, ' ') + text); }

    // The node the flow goes to from this pin, or 0.
    [[nodiscard]] int32_t next(int32_t node, const std::string& pin) const
    {
        const auto found = m_flowOut.find({node, pin});
        return found != m_flowOut.end() ? found->second : 0;
    }

    [[nodiscard]] static std::string slotOf(int32_t node) { return std::format("_v.n{}_", node); }

    // The Lua of the value an output pin gives.
    std::string valueOf(int32_t node, const std::string& pin)
    {
        const NodeKind* kind = kindOf(node);
        if (kind->role != NodeRole::Pure)
        {
            return slotOf(node) + pin;
        }
        if (std::ranges::find(m_evaluating, node) != m_evaluating.end())
        {
            problem(node, std::format("{} uses its own result; values cannot go in a circle", kind->title));
            return "nil";
        }
        m_evaluating.push_back(node);
        const std::unordered_map<std::string, std::string> inputs = inputsOf(*m_graph.findNode(node), *kind);
        m_evaluating.pop_back();
        return kind->emit(NodeEmit{.inputs = &inputs, .settings = &m_settings.at(node), .output = pin});
    }

    std::unordered_map<std::string, std::string> inputsOf(const GraphNode& node, const NodeKind& kind)
    {
        std::unordered_map<std::string, std::string> inputs;
        for (const PinSpec& pin : kind.inputs)
        {
            if (pin.type == PinType::Flow)
            {
                continue;
            }
            if (const auto link = m_valueIn.find({node.id, pin.name}); link != m_valueIn.end())
            {
                inputs[pin.name] = valueOf(link->second->fromNode, link->second->fromPin);
            }
            else if (pin.fallback == PinFallback::Literal)
            {
                const auto given = node.values.find(pin.name);
                inputs[pin.name] = literal(given != node.values.end() ? given->second : pin.literal, node.id);
            }
            else
            {
                inputs[pin.name] = pin.raw;
            }
        }
        return inputs;
    }

    // One input of a control node, such as a condition.
    std::string inputOf(const GraphNode& node, const NodeKind& kind, const std::string& pin)
    {
        return inputsOf(node, kind).at(pin);
    }

    void statement(int indent, const GraphNode& node, const NodeKind& kind, std::string text)
    {
        if (text.starts_with('('))
        {
            text.insert(text.begin(), ';'); // a line starting with a bracket would continue the line before it
        }
        add(indent, text + std::format("  -- {} #{}", kind.title, node.id));
    }

    // Writes the chain that starts at `node`. `path` holds the nodes of the chain being written, to find circles.
    void chain(int32_t node, int indent, std::vector<int32_t>& path)
    {
        const std::size_t depth = path.size();
        while (node != 0 && m_problems.empty())
        {
            if (std::ranges::find(path, node) != path.end())
            {
                problem(node, std::format("The flow comes back to {}; use a loop node to repeat things",
                                          kindOf(node)->title));
                break;
            }
            if (++m_statements > kMaxStatements)
            {
                problem(node, "The script has too many statements; chains that meet again are written out once for "
                              "each way in");
                break;
            }
            path.push_back(node);
            const GraphNode& graphNode = *m_graph.findNode(node);
            const NodeKind& kind = *kindOf(node);
            switch (kind.role)
            {
            case NodeRole::Action:
            {
                const std::unordered_map<std::string, std::string> inputs = inputsOf(graphNode, kind);
                statement(
                    indent, graphNode, kind,
                    kind.emit(NodeEmit{.inputs = &inputs, .settings = &m_settings.at(node), .slot = slotOf(node)}));
                node = next(node, "then");
                break;
            }
            case NodeRole::Branch:
                add(indent,
                    std::format("if {} then  -- {} #{}", inputOf(graphNode, kind, "condition"), kind.title, node));
                chain(next(node, "true"), indent + 1, path);
                add(indent, "else");
                chain(next(node, "false"), indent + 1, path);
                add(indent, "end");
                node = 0;
                break;
            case NodeRole::Sequence:
                for (const char* pin : {"then1", "then2", "then3"})
                {
                    chain(next(node, pin), indent, path);
                }
                node = 0;
                break;
            case NodeRole::ForLoop:
            {
                const std::unordered_map<std::string, std::string> inputs = inputsOf(graphNode, kind);
                const std::string variable = std::format("i{}", node);
                add(indent, std::format("for {} = {}, {} do  -- {} #{}", variable, inputs.at("first"),
                                        inputs.at("last"), kind.title, node));
                add(indent + 1, slotOf(node) + "index = " + variable);
                chain(next(node, "body"), indent + 1, path);
                add(indent, "end");
                node = next(node, "completed");
                break;
            }
            case NodeRole::WhileLoop:
                add(indent,
                    std::format("while {} do  -- {} #{}", inputOf(graphNode, kind, "condition"), kind.title, node));
                chain(next(node, "body"), indent + 1, path);
                add(indent, "end");
                node = next(node, "completed");
                break;
            case NodeRole::Event:
            case NodeRole::Pure:
                node = 0; // links into these were refused
                break;
            }
        }
        path.resize(depth);
    }

    void write()
    {
        add(0, "-- Written from a visual script. Change the graph, not this file.");
        // Settings reach the script as floats, so 1 would show as 1.0 without this.
        add(0, "local function _text(value)");
        add(1, "if math.type(value) == \"float\" and value == math.floor(value) and math.abs(value) < 1e15 then");
        add(2, "return string.format(\"%d\", value)");
        add(1, "end");
        add(1, "return tostring(value)");
        add(0, "end");
        add(0, "");
        add(0, "local Script = {");
        add(1, "properties = {");
        for (const GraphVariable& variable : m_graph.variables)
        {
            add(2, "[" + quote(variable.name) + "] = " + literal(variable.value, 0) + ",");
        }
        add(1, "},");
        add(0, "}");

        // The callbacks in the order their first event node comes in the graph.
        std::vector<const NodeKind*> callbacks;
        for (const GraphNode& node : m_graph.nodes)
        {
            const NodeKind* kind = kindOf(node.id);
            if (kind->role != NodeRole::Event ||
                std::ranges::any_of(callbacks, [&](const NodeKind* seen) { return seen->callback == kind->callback; }))
            {
                continue;
            }
            callbacks.push_back(kind);
        }
        for (const NodeKind* callback : callbacks)
        {
            std::string arguments;
            for (const std::string& argument : callback->arguments)
            {
                arguments += (arguments.empty() ? "" : ", ") + argument;
            }
            add(0, "");
            add(0, std::format("function Script:{}({})", callback->callback, arguments));
            add(1, "local _v = {}");
            for (const GraphNode& node : m_graph.nodes)
            {
                const NodeKind* kind = kindOf(node.id);
                if (kind->callback != callback->callback)
                {
                    continue;
                }
                add(1, std::format("-- {} #{}", kind->title, node.id));
                for (std::size_t index = 0; index < kind->arguments.size(); ++index)
                {
                    add(1, slotOf(node.id) + kind->outputs[index + 1].name + " = " + kind->arguments[index]);
                }
                std::vector<int32_t> path{node.id};
                chain(next(node.id, "then"), 1, path);
            }
            add(0, "end");
        }
        add(0, "");
        add(0, "return Script");
    }

    const VisualGraph& m_graph;
    std::vector<GraphProblem> m_problems;
    std::vector<std::string> m_lines;
    std::set<int32_t> m_ids;
    std::map<int32_t, const NodeKind*> m_kinds;
    std::map<int32_t, std::unordered_map<std::string, std::string>> m_settings;
    std::map<Pin, int32_t> m_flowOut;          // (node, flow output) -> the node the flow goes to
    std::map<Pin, const GraphLink*> m_valueIn; // (node, value input) -> its link
    std::vector<int32_t> m_evaluating;
    int m_statements = 0;
};

} // namespace

GraphCompilation compileGraph(const VisualGraph& graph)
{
    return Compiler(graph).run();
}

std::string describeProblems(const VisualGraph& graph, const std::vector<GraphProblem>& problems)
{
    std::string text;
    for (const GraphProblem& problem : problems)
    {
        const GraphNode* node = graph.findNode(problem.node);
        const NodeKind* kind = node != nullptr ? findNodeKind(node->kind) : nullptr;
        if (node != nullptr)
        {
            text += std::format("Node {}{}: ", node->id, kind != nullptr ? " (" + kind->title + ")" : std::string());
        }
        text += problem.message + "\n";
    }
    return text;
}

} // namespace rm
