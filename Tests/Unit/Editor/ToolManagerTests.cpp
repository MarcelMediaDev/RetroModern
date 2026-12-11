// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Editor/ToolManagerTests.cpp
//  Description: Tests of the tool registry and the built-in Select, Move, Rotate and Scale tools.
// =====================================================================================================================

#include "Editor/Application/EditorContext.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/TransformTools.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <vector>

namespace editor = rm::editor;

namespace
{

// Records the calls it gets.
class RecordingTool final : public editor::IViewportTool
{
public:
    RecordingTool(std::string id, std::vector<std::string>& log, char shortcut = 0)
        : m_id(std::move(id))
        , m_log(log)
        , m_shortcut(shortcut)
    {
    }

    [[nodiscard]] std::string_view id() const override { return m_id; }
    [[nodiscard]] const char* displayName() const override { return "Recording"; }
    [[nodiscard]] const char* tooltip() const override { return "Records calls."; }
    [[nodiscard]] const char* hint() const override { return "Nothing."; }
    [[nodiscard]] char shortcut() const override { return m_shortcut; }
    [[nodiscard]] bool selectsOnClick() const override { return false; }
    void onActivate(editor::EditorContext&) override { m_log.push_back("activate " + m_id); }
    void onDeactivate(editor::EditorContext&) override { m_log.push_back("deactivate " + m_id); }

private:
    std::string m_id;
    std::vector<std::string>& m_log;
    char m_shortcut;
};

} // namespace

TEST_CASE("The built-in tools are Select, Move, Rotate and Scale with their gizmos and shortcuts", "[editor][tools]")
{
    editor::EditorContext context;
    editor::registerTransformTools(context.tools);
    const auto tools = context.tools.tools();
    REQUIRE(tools.size() == 4);
    CHECK(tools[0]->id() == "select");
    CHECK(tools[1]->id() == "move");
    CHECK(tools[2]->id() == "rotate");
    CHECK(tools[3]->id() == "scale");
    for (const auto& tool : tools)
    {
        CHECK(std::string(tool->tooltip()).size() > 10);
        CHECK(std::string(tool->hint()).size() > 10);
        CHECK(tool->selectsOnClick());
    }
    CHECK_FALSE(tools[0]->gizmo().has_value());
    CHECK(tools[1]->gizmo() == editor::GizmoOperation::Move);
    CHECK(tools[2]->gizmo() == editor::GizmoOperation::Rotate);
    CHECK(tools[3]->gizmo() == editor::GizmoOperation::Scale);
    CHECK(context.tools.findByShortcut('W') == tools[1].get());
    CHECK(context.tools.findByShortcut('R') == tools[3].get());
    CHECK(context.tools.findByShortcut('Z') == nullptr);
    CHECK(context.tools.findByShortcut(0) == nullptr);

    // Activating a gizmo tool selects the gizmo's operation; Select is active first and Escape returns to it.
    CHECK(context.tools.active().id() == "select");
    REQUIRE(context.tools.setActive("rotate", context));
    CHECK(context.gizmo.operation == editor::GizmoOperation::Rotate);
    REQUIRE(context.tools.setActive("scale", context));
    CHECK(context.gizmo.operation == editor::GizmoOperation::Scale);
    CHECK(context.tools.returnToSelect(context));
    CHECK(context.tools.active().id() == "select");
    CHECK_FALSE(context.tools.returnToSelect(context));
}

TEST_CASE("Switching tools deactivates the old one and activates the new one", "[editor][tools]")
{
    editor::EditorContext context;
    std::vector<std::string> log;
    editor::ToolManager& tools = context.tools;
    tools.add(std::make_unique<RecordingTool>("select", log));
    tools.add(std::make_unique<RecordingTool>("place", log, 'P'));
    CHECK(log.empty()); // the first tool starts active without being activated

    CHECK(tools.setActive("place", context));
    CHECK(tools.setActive("place", context)); // already active: nothing happens
    CHECK_FALSE(tools.setActive("missing", context));
    CHECK(tools.active().id() == "place");
    CHECK(tools.returnToSelect(context));
    CHECK(log == std::vector<std::string>{"deactivate select", "activate place", "deactivate place", "activate select"});
    CHECK_FALSE(tools.find("place")->selectsOnClick());
    CHECK(tools.find("nothing") == nullptr);
}
