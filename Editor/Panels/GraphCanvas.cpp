// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Panels/GraphCanvas.cpp
//  Description: Implementation of the visual script canvas.
// =====================================================================================================================

#include "Editor/Panels/GraphCanvas.h"

#include "Editor/UI/Theme.h"
#include "Engine/Scripting/VisualGraphNodes.h"

#include <imgui-node-editor/imgui_node_editor.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <format>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace ed = ax::NodeEditor;

namespace rm::editor
{

namespace
{

constexpr uintptr_t kPinsPerSide = 128;
constexpr std::size_t kMaxTextLength = 256;

// A pin is told apart by its node, side and place in the node's list: nodes * 256 + side * 128 + index.
ed::PinId pinIdOf(int32_t node, bool output, std::size_t index)
{
    return ed::PinId(static_cast<uintptr_t>(node) * kPinsPerSide * 2 + (output ? kPinsPerSide : 0) + index);
}

struct PinRef
{
    int32_t node = 0;
    bool output = false;
    std::size_t index = 0;
};

PinRef decode(ed::PinId id)
{
    const uintptr_t value = id.Get();
    return {static_cast<int32_t>(value / (kPinsPerSide * 2)), (value % (kPinsPerSide * 2)) >= kPinsPerSide,
            static_cast<std::size_t>(value % kPinsPerSide)};
}

ImVec4 pinColor(PinType type)
{
    switch (type)
    {
    case PinType::Flow:
        return {1.0f, 1.0f, 1.0f, 1.0f};
    case PinType::Number:
        return {0.45f, 0.85f, 0.55f, 1.0f};
    case PinType::Text:
        return {0.95f, 0.65f, 0.35f, 1.0f};
    case PinType::Bool:
        return {0.85f, 0.35f, 0.35f, 1.0f};
    case PinType::Object:
        return {0.40f, 0.65f, 0.95f, 1.0f};
    case PinType::Vector:
        return {0.90f, 0.85f, 0.35f, 1.0f};
    case PinType::Any:
        return {0.70f, 0.70f, 0.75f, 1.0f};
    }
    return {1.0f, 1.0f, 1.0f, 1.0f};
}

ImVec4 titleColor(NodeRole role)
{
    switch (role)
    {
    case NodeRole::Event:
        return {0.95f, 0.45f, 0.45f, 1.0f};
    case NodeRole::Branch:
    case NodeRole::Sequence:
    case NodeRole::ForLoop:
    case NodeRole::WhileLoop:
        return {0.95f, 0.75f, 0.35f, 1.0f};
    case NodeRole::Action:
        return {0.55f, 0.80f, 0.95f, 1.0f};
    case NodeRole::Pure:
        return {0.65f, 0.90f, 0.65f, 1.0f};
    }
    return {1.0f, 1.0f, 1.0f, 1.0f};
}

void drawPinIcon(PinType type, bool linked)
{
    const float size = ImGui::GetTextLineHeight();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(size, size));
    ImDrawList* list = ImGui::GetWindowDrawList();
    const ImVec2 center(at.x + size * 0.5f, at.y + size * 0.5f);
    const ImU32 color = ImGui::ColorConvertFloat4ToU32(pinColor(type));
    if (type == PinType::Flow)
    {
        const ImVec2 a(center.x - size * 0.3f, center.y - size * 0.38f);
        const ImVec2 b(center.x + size * 0.4f, center.y);
        const ImVec2 c(center.x - size * 0.3f, center.y + size * 0.38f);
        if (linked)
        {
            list->AddTriangleFilled(a, b, c, color);
        }
        else
        {
            list->AddTriangle(a, b, c, color, 1.5f);
        }
    }
    else if (linked)
    {
        list->AddCircleFilled(center, size * 0.3f, color);
    }
    else
    {
        list->AddCircle(center, size * 0.3f, color, 12, 1.5f);
    }
}

std::string lowered(std::string_view text)
{
    std::string result(text);
    std::ranges::transform(result, result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

// The value an unlinked input shows: what the node holds, or what the pin starts with.
GraphValue shownValue(const GraphNode& node, const PinSpec& pin)
{
    const auto found = node.values.find(pin.name);
    return found != node.values.end() ? found->second : pin.literal;
}

} // namespace

struct GraphCanvas::Frame
{
    VisualGraph& graph;
    const GraphCompilation& compiled;
    std::set<std::pair<int32_t, std::string>> linkedInputs;
    std::set<std::pair<int32_t, std::string>> linkedOutputs;
    std::set<int32_t> problemNodes;
    std::vector<int> deletedLinks;     // indices in graph.links
    std::vector<int32_t> deletedNodes; // node ids
    std::vector<GraphLink> addedLinks;
    std::vector<std::string> addedNodes; // kinds, placed at m_addAt
};

GraphCanvas::GraphCanvas(std::function<void()> beforeChange)
    : m_beforeChange(std::move(beforeChange))
{
}

GraphCanvas::~GraphCanvas()
{
    release();
}

void GraphCanvas::release()
{
    if (m_editor != nullptr)
    {
        ed::DestroyEditor(m_editor);
        m_editor = nullptr;
    }
}

void GraphCanvas::graphReplaced(bool showAll)
{
    m_placed.clear();
    if (showAll)
    {
        m_fitFrames = 2;
    }
}

void GraphCanvas::startChange(bool singleStep)
{
    if (singleStep || !m_inGesture)
    {
        m_beforeChange();
    }
    m_inGesture = !singleStep;
    m_edited = true;
}

void GraphCanvas::endGesture()
{
    if (ImGui::IsItemDeactivated())
    {
        m_inGesture = false;
    }
}

CanvasResult GraphCanvas::draw(VisualGraph& graph, const GraphCompilation& compiled, const ImVec2& size)
{
    if (m_editor == nullptr)
    {
        ed::Config config;
        config.SettingsFile = nullptr; // node positions are kept in the graph file
        m_editor = ed::CreateEditor(&config);
    }
    m_edited = false;
    Frame frame{graph, compiled, {}, {}, {}, {}, {}, {}, {}};
    for (const GraphLink& link : graph.links)
    {
        frame.linkedInputs.emplace(link.toNode, link.toPin);
        frame.linkedOutputs.emplace(link.fromNode, link.fromPin);
    }
    for (const GraphProblem& problem : compiled.problems)
    {
        frame.problemNodes.insert(problem.node);
    }

    CanvasResult result;
    ed::SetCurrentEditor(m_editor);
    ed::Begin("graph canvas", size);
    for (const GraphNode& node : graph.nodes)
    {
        if (m_placed.insert(node.id).second)
        {
            ed::SetNodePosition(ed::NodeId(static_cast<uintptr_t>(node.id)), ImVec2(node.x, node.y));
        }
    }
    for (GraphNode& node : graph.nodes)
    {
        drawNode(frame, node);
    }
    drawLinks(frame);
    handleCreate(frame);
    handleDelete(frame);
    handleMenus(frame);
    for (GraphNode& node : graph.nodes)
    {
        const ImVec2 at = ed::GetNodePosition(ed::NodeId(static_cast<uintptr_t>(node.id)));
        if (std::abs(at.x - node.x) > 0.01f || std::abs(at.y - node.y) > 0.01f)
        {
            node.x = at.x;
            node.y = at.y;
            result.moved = true;
        }
    }
    if (m_fitFrames > 0 && --m_fitFrames == 0)
    {
        ed::NavigateToContent(0.0f);
    }
    ed::End();
    ed::SetCurrentEditor(nullptr);

    // Changes that would break the loops above are made once the editor has been left.
    if (!frame.deletedLinks.empty() || !frame.deletedNodes.empty() || !frame.addedLinks.empty() ||
        !frame.addedNodes.empty())
    {
        startChange(true);
        std::ranges::sort(frame.deletedLinks, std::greater<>());
        for (const int index : frame.deletedLinks)
        {
            graph.links.erase(graph.links.begin() + index);
        }
        for (const int32_t id : frame.deletedNodes)
        {
            std::erase_if(graph.nodes, [id](const GraphNode& node) { return node.id == id; });
            std::erase_if(graph.links,
                          [id](const GraphLink& link) { return link.fromNode == id || link.toNode == id; });
            m_placed.erase(id);
        }
        for (GraphLink& link : frame.addedLinks)
        {
            // An input takes one value and an output goes to one place, so a new link replaces the one it meets.
            const NodeKind* from = findNodeKind(graph.findNode(link.fromNode)->kind);
            const bool flow = from->findOutput(link.fromPin)->type == PinType::Flow;
            std::erase_if(graph.links,
                          [&](const GraphLink& old)
                          {
                              return flow ? (old.fromNode == link.fromNode && old.fromPin == link.fromPin)
                                          : (old.toNode == link.toNode && old.toPin == link.toPin);
                          });
            graph.links.push_back(std::move(link));
        }
        for (const std::string& kind : frame.addedNodes)
        {
            int32_t id = 0;
            [[maybe_unused]] const bool added = addNode(graph, kind, m_addAt.x, m_addAt.y, id);
            m_addAt.x += 24.0f;
            m_addAt.y += 24.0f;
        }
    }
    result.edited = m_edited;
    return result;
}

void GraphCanvas::drawNode(Frame& frame, GraphNode& node)
{
    const NodeKind* kind = findNodeKind(node.kind);
    const bool problem = frame.problemNodes.contains(node.id);
    if (problem)
    {
        ed::PushStyleColor(ed::StyleColor_NodeBorder, defaultTheme().colors.error);
    }
    ed::BeginNode(ed::NodeId(static_cast<uintptr_t>(node.id)));
    ImGui::PushID(node.id);
    if (kind == nullptr)
    {
        ImGui::TextColored(defaultTheme().colors.error, "Unknown node");
        ImGui::TextUnformatted(node.kind.c_str());
    }
    else
    {
        ImGui::TextColored(titleColor(kind->role), "%s", kind->title.c_str());
        ImGui::BeginGroup();
        for (std::size_t index = 0; index < kind->inputs.size(); ++index)
        {
            const PinSpec& pin = kind->inputs[index];
            const bool linked = frame.linkedInputs.contains({node.id, pin.name});
            ed::BeginPin(pinIdOf(node.id, false, index), ed::PinKind::Input);
            ed::PinPivotAlignment(ImVec2(0.0f, 0.5f));
            ed::PinPivotSize(ImVec2(0.0f, 0.0f));
            drawPinIcon(pin.type, linked);
            if (!pin.label.empty())
            {
                ImGui::SameLine();
                ImGui::TextUnformatted(pin.label.c_str());
            }
            ed::EndPin();
            if (!linked && pin.type != PinType::Flow && pin.fallback == PinFallback::Literal)
            {
                ImGui::SameLine();
                drawLiteral(node, pin);
            }
        }
        ImGui::EndGroup();
        if (!kind->outputs.empty())
        {
            ImGui::SameLine(0.0f, ImGui::GetFontSize() * 2.0f);
            ImGui::BeginGroup();
            for (std::size_t index = 0; index < kind->outputs.size(); ++index)
            {
                const PinSpec& pin = kind->outputs[index];
                ed::BeginPin(pinIdOf(node.id, true, index), ed::PinKind::Output);
                ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
                ed::PinPivotSize(ImVec2(0.0f, 0.0f));
                if (!pin.label.empty())
                {
                    ImGui::TextUnformatted(pin.label.c_str());
                    ImGui::SameLine();
                }
                drawPinIcon(pin.type, frame.linkedOutputs.contains({node.id, pin.name}));
                ed::EndPin();
            }
            ImGui::EndGroup();
        }
        for (const SettingSpec& setting : kind->settings)
        {
            drawSetting(frame, node, setting);
        }
    }
    ImGui::PopID();
    ed::EndNode();
    if (problem)
    {
        ed::PopStyleColor();
    }
}

void GraphCanvas::drawLiteral(GraphNode& node, const PinSpec& pin)
{
    ImGui::PushID(pin.name.c_str());
    GraphValue value = shownValue(node, pin);
    if (pin.type == PinType::Any)
    {
        // The box can hold a number, text or true/false; this button picks which.
        const char* label =
            std::holds_alternative<double>(value) ? "123" : (std::holds_alternative<bool>(value) ? "T/F" : "abc");
        if (ImGui::SmallButton(label))
        {
            startChange(true);
            node.values[pin.name] =
                std::holds_alternative<double>(value)
                    ? GraphValue(std::string())
                    : (std::holds_alternative<std::string>(value) ? GraphValue(false) : GraphValue(0.0));
            value = node.values[pin.name];
        }
        ImGui::SetItemTooltip("What kind of value to type in: a number, text, or true/false.");
        ImGui::SameLine();
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5.0f);
    if (double* number = std::get_if<double>(&value))
    {
        if (ImGui::DragScalar("##value", ImGuiDataType_Double, number, 0.05f, nullptr, nullptr, "%.6g"))
        {
            startChange(false);
            node.values[pin.name] = *number;
        }
        endGesture();
    }
    else if (bool* flag = std::get_if<bool>(&value))
    {
        if (ImGui::Checkbox("##value", flag))
        {
            startChange(true);
            node.values[pin.name] = *flag;
        }
    }
    else
    {
        std::array<char, kMaxTextLength> buffer{};
        const std::string& text = std::get<std::string>(value);
        std::copy_n(text.begin(), std::min(text.size(), buffer.size() - 1), buffer.begin());
        if (ImGui::InputText("##value", buffer.data(), buffer.size()))
        {
            startChange(false);
            node.values[pin.name] = std::string(buffer.data());
        }
        endGesture();
    }
    ImGui::PopID();
}

void GraphCanvas::drawSetting(Frame& frame, GraphNode& node, const SettingSpec& setting)
{
    ImGui::PushID(setting.name.c_str());
    const auto found = node.values.find(setting.name);
    const std::string current = found != node.values.end() && std::holds_alternative<std::string>(found->second)
                                    ? std::get<std::string>(found->second)
                                    : setting.fallback;
    ImGui::TextUnformatted(setting.label.c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
    if (setting.type == SettingType::Text)
    {
        std::array<char, kMaxTextLength> buffer{};
        std::copy_n(current.begin(), std::min(current.size(), buffer.size() - 1), buffer.begin());
        if (ImGui::InputText("##setting", buffer.data(), buffer.size()))
        {
            startChange(false);
            node.values[setting.name] = std::string(buffer.data());
        }
        endGesture();
    }
    else
    {
        std::vector<std::string> options = setting.options;
        if (setting.type == SettingType::Variable)
        {
            for (const GraphVariable& variable : frame.graph.variables)
            {
                options.push_back(variable.name);
            }
        }
        if (ImGui::BeginCombo("##setting", current.empty() ? "(pick one)" : current.c_str()))
        {
            for (const std::string& option : options)
            {
                if (ImGui::Selectable(option.c_str(), option == current))
                {
                    startChange(true);
                    node.values[setting.name] = option;
                }
            }
            ImGui::EndCombo();
        }
    }
    ImGui::PopID();
}

void GraphCanvas::drawLinks(const Frame& frame)
{
    for (std::size_t index = 0; index < frame.graph.links.size(); ++index)
    {
        const GraphLink& link = frame.graph.links[index];
        const GraphNode* from = frame.graph.findNode(link.fromNode);
        const GraphNode* to = frame.graph.findNode(link.toNode);
        const NodeKind* fromKind = from != nullptr ? findNodeKind(from->kind) : nullptr;
        const NodeKind* toKind = to != nullptr ? findNodeKind(to->kind) : nullptr;
        if (fromKind == nullptr || toKind == nullptr)
        {
            continue;
        }
        const PinSpec* output = fromKind->findOutput(link.fromPin);
        const PinSpec* input = toKind->findInput(link.toPin);
        if (output == nullptr || input == nullptr)
        {
            continue;
        }
        ed::Link(ed::LinkId(index + 1),
                 pinIdOf(link.fromNode, true, static_cast<std::size_t>(output - fromKind->outputs.data())),
                 pinIdOf(link.toNode, false, static_cast<std::size_t>(input - toKind->inputs.data())),
                 pinColor(output->type), 2.0f);
    }
}

void GraphCanvas::handleCreate(Frame& frame)
{
    if (!ed::BeginCreate(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), 2.0f))
    {
        ed::EndCreate();
        return;
    }
    ed::PinId first;
    ed::PinId second;
    if (ed::QueryNewLink(&first, &second) && first && second)
    {
        PinRef from = decode(first);
        PinRef to = decode(second);
        if (!from.output)
        {
            std::swap(from, to);
        }
        const GraphNode* fromNode = frame.graph.findNode(from.node);
        const GraphNode* toNode = frame.graph.findNode(to.node);
        const NodeKind* fromKind = fromNode != nullptr ? findNodeKind(fromNode->kind) : nullptr;
        const NodeKind* toKind = toNode != nullptr ? findNodeKind(toNode->kind) : nullptr;
        const bool valid =
            fromKind != nullptr && toKind != nullptr && from.output && !to.output && from.node != to.node &&
            from.index < fromKind->outputs.size() && to.index < toKind->inputs.size() &&
            (fromKind->outputs[from.index].type == PinType::Flow) == (toKind->inputs[to.index].type == PinType::Flow);
        if (!valid)
        {
            ed::RejectNewItem(ImVec4(0.9f, 0.3f, 0.3f, 1.0f), 2.0f);
        }
        else if (ed::AcceptNewItem(ImVec4(0.5f, 0.9f, 0.5f, 1.0f), 3.0f))
        {
            const GraphLink link{from.node, fromKind->outputs[from.index].name, to.node, toKind->inputs[to.index].name};
            if (std::ranges::find(frame.graph.links, link) == frame.graph.links.end())
            {
                frame.addedLinks.push_back(link);
            }
        }
    }
    ed::EndCreate();
}

void GraphCanvas::handleDelete(Frame& frame)
{
    if (ed::BeginDelete())
    {
        ed::LinkId link;
        while (ed::QueryDeletedLink(&link))
        {
            if (ed::AcceptDeletedItem() && link.Get() >= 1 && link.Get() <= frame.graph.links.size())
            {
                frame.deletedLinks.push_back(static_cast<int>(link.Get()) - 1);
            }
        }
        ed::NodeId node;
        while (ed::QueryDeletedNode(&node))
        {
            if (ed::AcceptDeletedItem())
            {
                frame.deletedNodes.push_back(static_cast<int32_t>(node.Get()));
            }
        }
    }
    ed::EndDelete();
}

void GraphCanvas::handleMenus(Frame& frame)
{
    // The canvas moves the mouse into canvas space while it is active; suspending gives the screen position back.
    ed::Suspend();
    const ImVec2 canvasMouse = ed::ScreenToCanvas(ImGui::GetMousePos());
    ed::NodeId node;
    ed::LinkId link;
    if (ed::ShowNodeContextMenu(&node))
    {
        m_menuNode = static_cast<int32_t>(node.Get());
        ImGui::OpenPopup("graph node menu");
    }
    else if (ed::ShowLinkContextMenu(&link))
    {
        m_menuLink = static_cast<int>(link.Get()) - 1;
        ImGui::OpenPopup("graph link menu");
    }
    else if (ed::ShowBackgroundContextMenu())
    {
        m_addAt = canvasMouse;
        m_search.clear();
        ImGui::OpenPopup("graph add menu");
    }
    if (ImGui::BeginPopup("graph node menu"))
    {
        if (ImGui::MenuItem("Delete Node"))
        {
            ed::DeleteNode(ed::NodeId(static_cast<uintptr_t>(m_menuNode)));
        }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopup("graph link menu"))
    {
        if (ImGui::MenuItem("Delete Link"))
        {
            ed::DeleteLink(ed::LinkId(static_cast<uintptr_t>(m_menuLink + 1)));
        }
        ImGui::EndPopup();
    }
    drawAddMenu(frame);
    ed::Resume();
}

void GraphCanvas::drawAddMenu(Frame& frame)
{
    if (!ImGui::BeginPopup("graph add menu"))
    {
        return;
    }
    if (ImGui::IsWindowAppearing())
    {
        ImGui::SetKeyboardFocusHere();
    }
    std::array<char, 64> buffer{};
    std::copy_n(m_search.begin(), std::min(m_search.size(), buffer.size() - 1), buffer.begin());
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
    if (ImGui::InputTextWithHint("##search", "Search nodes...", buffer.data(), buffer.size()))
    {
        m_search = buffer.data();
    }
    const auto choose = [&](const NodeKind& kind)
    {
        if (ImGui::MenuItem(kind.title.c_str()))
        {
            frame.addedNodes.push_back(kind.id);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SetItemTooltip("%s", kind.help.c_str());
    };
    if (!m_search.empty())
    {
        const std::string wanted = lowered(m_search);
        for (const NodeKind& kind : nodeKinds())
        {
            if (lowered(kind.title).find(wanted) != std::string::npos ||
                lowered(kind.category).find(wanted) != std::string::npos)
            {
                choose(kind);
            }
        }
    }
    else
    {
        std::vector<std::string> categories;
        for (const NodeKind& kind : nodeKinds())
        {
            if (std::ranges::find(categories, kind.category) == categories.end())
            {
                categories.push_back(kind.category);
            }
        }
        for (const std::string& name : categories)
        {
            if (!ImGui::BeginMenu(name.c_str()))
            {
                continue;
            }
            for (const NodeKind& kind : nodeKinds())
            {
                if (kind.category == name)
                {
                    choose(kind);
                }
            }
            ImGui::EndMenu();
        }
    }
    ImGui::EndPopup();
}

} // namespace rm::editor
