// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Serialization/VisualGraphSerializer.cpp
//  Description: Implementation of the visual script file format.
// =====================================================================================================================

#include "Engine/Serialization/VisualGraphSerializer.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/JsonDocument.h"

#include <array>
#include <cmath>
#include <format>
#include <utility>
#include <vector>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::array<detail::Migration, 0> kGraphMigrations{};
constexpr detail::FileFormat kGraphFile{kGraphFormat, kGraphFormatVersion, kGraphMigrations};

Json toJson(const GraphValue& value)
{
    if (const bool* flag = std::get_if<bool>(&value))
    {
        return *flag;
    }
    if (const double* number = std::get_if<double>(&value))
    {
        return *number;
    }
    return std::get<std::string>(value);
}

Json pinJson(int32_t node, const std::string& pin)
{
    Json json = Json::object();
    json["node"] = node;
    json["pin"] = pin;
    return json;
}

struct Reader
{
    std::string_view source;

    [[nodiscard]] Error fail(const std::string& pointer, std::string_view problem) const
    {
        return Error{ErrorCode::ParseError, std::format("{}: {}: {}", source, pointer, problem)};
    }

    // A value of a pin or variable: a number, true or false, or text.
    [[nodiscard]] Result<GraphValue> value(const Json& json, const std::string& pointer) const
    {
        if (json.is_boolean())
        {
            return GraphValue(json.get<bool>());
        }
        if (json.is_number() && std::isfinite(json.get<double>()))
        {
            return GraphValue(json.get<double>());
        }
        if (json.is_string())
        {
            return GraphValue(json.get<std::string>());
        }
        return std::unexpected(fail(pointer, "must be a number, true or false, or text"));
    }

    [[nodiscard]] Result<std::string> text(const Json& parent, const char* field, const std::string& pointer) const
    {
        const auto found = parent.find(field);
        if (found == parent.end() || !found->is_string())
        {
            return std::unexpected(fail(pointer + "/" + field, "must be text"));
        }
        return found->get<std::string>();
    }

    [[nodiscard]] Result<int32_t> whole(const Json& parent, const char* field, const std::string& pointer) const
    {
        const auto found = parent.find(field);
        if (found == parent.end() || !found->is_number_integer() || found->get<int64_t>() < 0 ||
            found->get<int64_t>() > 2000000000)
        {
            return std::unexpected(fail(pointer + "/" + field, "must be a whole number from 0 up"));
        }
        return found->get<int32_t>();
    }

    [[nodiscard]] Result<GraphVariable> variable(const Json& json, const std::string& pointer) const
    {
        if (!json.is_object())
        {
            return std::unexpected(fail(pointer, "must be an object"));
        }
        const Result<std::string> name = text(json, "name", pointer);
        if (!name)
        {
            return std::unexpected(name.error());
        }
        const auto value = json.find("value");
        if (value == json.end())
        {
            return std::unexpected(fail(pointer + "/value", "is missing"));
        }
        const Result<GraphValue> read = this->value(*value, pointer + "/value");
        if (!read)
        {
            return std::unexpected(read.error());
        }
        return GraphVariable{*name, *read};
    }

    [[nodiscard]] Result<GraphNode> node(const Json& json, const std::string& pointer) const
    {
        if (!json.is_object())
        {
            return std::unexpected(fail(pointer, "must be an object"));
        }
        GraphNode node;
        const Result<int32_t> id = whole(json, "id", pointer);
        const Result<std::string> kind = text(json, "kind", pointer);
        if (!id || !kind)
        {
            return std::unexpected(!id ? id.error() : kind.error());
        }
        node.id = *id;
        node.kind = *kind;
        for (const auto& [field, target] : {std::pair{"x", &node.x}, std::pair{"y", &node.y}})
        {
            const auto found = json.find(field);
            if (found != json.end())
            {
                if (!found->is_number() || !std::isfinite(found->get<double>()))
                {
                    return std::unexpected(fail(pointer + "/" + field, "must be a number"));
                }
                *target = found->get<float>();
            }
        }
        if (const auto values = json.find("values"); values != json.end())
        {
            if (!values->is_object())
            {
                return std::unexpected(fail(pointer + "/values", "must be an object"));
            }
            for (const auto& [name, item] : values->items())
            {
                const Result<GraphValue> read = value(item, pointer + "/values/" + name);
                if (!read)
                {
                    return std::unexpected(read.error());
                }
                node.values[name] = *read;
            }
        }
        return node;
    }

    [[nodiscard]] Result<GraphLink> link(const Json& json, const std::string& pointer) const
    {
        if (!json.is_object())
        {
            return std::unexpected(fail(pointer, "must be an object"));
        }
        GraphLink link;
        for (const char* side : {"from", "to"})
        {
            const auto found = json.find(side);
            if (found == json.end() || !found->is_object())
            {
                return std::unexpected(fail(pointer + "/" + side, "must be an object with a node and a pin"));
            }
            const std::string where = pointer + "/" + side;
            const Result<int32_t> node = whole(*found, "node", where);
            const Result<std::string> pin = text(*found, "pin", where);
            if (!node || !pin)
            {
                return std::unexpected(!node ? node.error() : pin.error());
            }
            (std::string_view(side) == "from" ? link.fromNode : link.toNode) = *node;
            (std::string_view(side) == "from" ? link.fromPin : link.toPin) = *pin;
        }
        return link;
    }
};

// Reads the list `field` of `data`, if it has one, with `read` for each item, into `target`.
template <typename Item>
Result<void> readList(const Json& data, const char* field, const Reader& reader,
                      Result<Item> (Reader::*read)(const Json&, const std::string&) const, std::vector<Item>& target)
{
    const auto found = data.find(field);
    if (found == data.end())
    {
        return {};
    }
    const std::string pointer = std::string("/data/") + field;
    if (!found->is_array())
    {
        return std::unexpected(reader.fail(pointer, "must be a list"));
    }
    for (std::size_t index = 0; index < found->size(); ++index)
    {
        Result<Item> item = (reader.*read)((*found)[index], pointer + "/" + std::to_string(index));
        if (!item)
        {
            return std::unexpected(item.error());
        }
        target.push_back(std::move(*item));
    }
    return {};
}

} // namespace

std::string serializeGraph(const VisualGraph& graph)
{
    Json data = Json::object();
    Json variables = Json::array();
    for (const GraphVariable& variable : graph.variables)
    {
        Json item = Json::object();
        item["name"] = variable.name;
        item["value"] = toJson(variable.value);
        variables.push_back(std::move(item));
    }
    data["variables"] = std::move(variables);
    Json nodes = Json::array();
    for (const GraphNode& node : graph.nodes)
    {
        Json item = Json::object();
        item["id"] = node.id;
        item["kind"] = node.kind;
        item["x"] = node.x;
        item["y"] = node.y;
        Json values = Json::object();
        for (const auto& [name, value] : node.values)
        {
            values[name] = toJson(value);
        }
        item["values"] = std::move(values);
        nodes.push_back(std::move(item));
    }
    data["nodes"] = std::move(nodes);
    Json links = Json::array();
    for (const GraphLink& link : graph.links)
    {
        Json item = Json::object();
        item["from"] = pinJson(link.fromNode, link.fromPin);
        item["to"] = pinJson(link.toNode, link.toPin);
        links.push_back(std::move(item));
    }
    data["links"] = std::move(links);
    return detail::documentToText(kGraphFile, std::move(data));
}

Result<VisualGraph> deserializeGraph(std::string_view text, std::string_view sourceName)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kGraphFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    const Reader reader{sourceName};
    if (!data.is_object())
    {
        return std::unexpected(reader.fail("/data", "must be an object"));
    }
    VisualGraph graph;
    if (const Result<void> read = readList(data, "variables", reader, &Reader::variable, graph.variables); !read)
    {
        return std::unexpected(read.error());
    }
    if (const Result<void> read = readList(data, "nodes", reader, &Reader::node, graph.nodes); !read)
    {
        return std::unexpected(read.error());
    }
    if (const Result<void> read = readList(data, "links", reader, &Reader::link, graph.links); !read)
    {
        return std::unexpected(read.error());
    }
    return graph;
}
Result<void> saveGraph(const std::filesystem::path& path, const VisualGraph& graph)
{
    return writeTextFileAtomically(path, serializeGraph(graph));
}

Result<VisualGraph> loadGraph(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeGraph(*text, pathToUtf8(path));
}

} // namespace rm