// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/RepeatTool.cpp
//  Description: Implementation of the Repeat tool.
// =====================================================================================================================
#include "Editor/Tools/RepeatTool.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Scene/Arrange.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/Tools/ViewportTool.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Overlay.h"
#include "Engine/Scene/GameObject.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

#include <algorithm>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr int kMaxCount = 100;
constexpr std::size_t kMaxObjects = 600; // copies made at once, so one slip does not fill the scene

enum class Layout : int
{
    Line,
    Circle,
};

class RepeatTool final : public IViewportTool
{
public:
    [[nodiscard]] std::string_view id() const override { return kRepeatToolId; }
    [[nodiscard]] const char* displayName() const override { return "Repeat"; }
    [[nodiscard]] const char* tooltip() const override
    {
        return "Copy the selection many times along a line or around a circle, such as fence posts or columns (Y).";
    }
    [[nodiscard]] const char* hint() const override
    {
        return "Select what to copy, set the count and spacing in Tool Settings, check the preview, then press Enter "
               "or Make copies.";
    }
    [[nodiscard]] char shortcut() const override { return 'Y'; }

    void onInput(ToolContext& context, const ViewportInput& input) override
    {
        if (input.enterPressed)
        {
            apply(context.editor);
        }
    }

    void drawOverlay(ToolContext& context, ViewportOverlay& overlay) override
    {
        EditorContext& editor = context.editor;
        const std::optional<WorldBox> box = selectionBox(editor);
        if (!box)
        {
            return;
        }
        overlay.box(box->min, box->max, glm::mat4(1.0f), OverlayColor::Accent);
        for (int i = 1; i < m_count; ++i)
        {
            overlay.box(box->min, box->max, copyTransform(*box, i), OverlayColor::Preview);
        }
    }

    void drawSettings(EditorContext& editor) override
    {
        int layout = static_cast<int>(m_layout);
        ImGui::RadioButton("Along a line", &layout, static_cast<int>(Layout::Line));
        ImGui::SameLine();
        ImGui::RadioButton("Around a circle", &layout, static_cast<int>(Layout::Circle));
        m_layout = static_cast<Layout>(layout);
        ui::helpTooltip("A row of copies, or copies spread evenly around a circle whose edge passes through the "
                        "selection.");
        ImGui::SliderInt("Number in total", &m_count, 2, kMaxCount);
        ui::helpTooltip("How many there will be, counting the original.");
        if (m_layout == Layout::Line)
        {
            ImGui::Combo("Direction", &m_axis, "Along X\0Up (Y)\0Along Z\0");
            ImGui::DragFloat("Gap (m)", &m_gap, 0.05f, -100.0f, 100.0f, "%.2f");
            ui::helpTooltip("Space between one copy and the next. 0 puts them side by side; negative overlaps them.");
            ImGui::DragFloat("Turn each by (degrees)", &m_turn, 0.5f, -180.0f, 180.0f, "%.1f");
            ui::helpTooltip("Each copy is turned this much more than the one before, around the vertical axis.");
        }
        else
        {
            ImGui::DragFloat("Radius (m)", &m_radius, 0.1f, 0.1f, 1000.0f, "%.2f");
            ImGui::Combo("Circle lies", &m_side, "To the right (X)\0Ahead (Z)\0");
            ui::helpTooltip("Which side of the selection the middle of the circle is on.");
            ImGui::Checkbox("Face outwards", &m_turnWithCircle);
            ui::helpTooltip("Turn each copy as it goes round, like seats around a table. Off keeps every copy "
                            "facing the way the original does.");
        }
        const std::vector<Guid> roots = selectedRoots(editor.scene, editor.selection);
        const bool tooMany = roots.size() * static_cast<std::size_t>(std::max(m_count - 1, 0)) > kMaxObjects;
        ImGui::BeginDisabled(roots.empty() || tooMany);
        if (ImGui::Button("Make copies"))
        {
            apply(editor);
        }
        ImGui::EndDisabled();
        ui::helpTooltip("Creates the copies as one undo step (Enter also does it).");
        if (roots.empty())
        {
            ImGui::TextWrapped("Select what to copy first.");
        }
        else if (tooMany)
        {
            ImGui::TextWrapped("That would make more than %zu objects at once. Lower the number.", kMaxObjects);
        }
    }

private:
    static std::optional<WorldBox> selectionBox(EditorContext& editor)
    {
        std::optional<WorldBox> result;
        for (const Guid& id : selectedRoots(editor.scene, editor.selection))
        {
            const GameObject object = editor.scene.findByGuid(id);
            if (!object.isValid() || object.isFolder())
            {
                continue;
            }
            if (const std::optional<WorldBox> box = subtreeBox(object, editor.resources))
            {
                result = result ? WorldBox{glm::min(result->min, box->min), glm::max(result->max, box->max)} : *box;
            }
        }
        return result;
    }

    // The world transform that turns the selection into copy number `i`.
    [[nodiscard]] glm::mat4 copyTransform(const WorldBox& box, int i) const
    {
        const glm::vec3 pivot = (box.min + box.max) * 0.5f;
        const glm::vec3 up(0.0f, 1.0f, 0.0f);
        if (m_layout == Layout::Line)
        {
            glm::vec3 step{0.0f};
            step[m_axis] = (box.max[m_axis] - box.min[m_axis]) + m_gap;
            const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(m_turn * static_cast<float>(i)), up);
            return glm::translate(glm::mat4(1.0f), step * static_cast<float>(i)) *
                   glm::translate(glm::mat4(1.0f), pivot) * turn * glm::translate(glm::mat4(1.0f), -pivot);
        }
        const glm::vec3 towards = m_side == 0 ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);
        const glm::vec3 centre = pivot + towards * m_radius;
        const float angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(m_count);
        const glm::mat4 around = glm::translate(glm::mat4(1.0f), centre) * glm::rotate(glm::mat4(1.0f), angle, up) *
                                 glm::translate(glm::mat4(1.0f), -centre);
        if (m_turnWithCircle)
        {
            return around;
        }
        return around * glm::translate(glm::mat4(1.0f), pivot) * glm::rotate(glm::mat4(1.0f), -angle, up) *
               glm::translate(glm::mat4(1.0f), -pivot);
    }

    void apply(EditorContext& editor)
    {
        const std::vector<Guid> roots = selectedRoots(editor.scene, editor.selection);
        const std::optional<WorldBox> box = selectionBox(editor);
        if (roots.empty() || !box || m_count < 2 ||
            roots.size() * static_cast<std::size_t>(m_count - 1) > kMaxObjects)
        {
            return;
        }
        std::vector<std::unique_ptr<ICommand>> commands;
        std::vector<Guid> copies;
        const std::string name = std::format("Repeat {} Times", m_count);
        for (int i = 1; i < m_count; ++i)
        {
            appendCopyCommands(editor, roots, copyTransform(*box, i), name, commands, copies);
        }
        editor.history.endEdit();
        editor.history.execute(std::make_unique<CommandGroup>(name, std::move(commands)));
        editor.history.endEdit();
        std::vector<Guid> all = roots;
        all.insert(all.end(), copies.begin(), copies.end());
        editor.selection.set(all);
    }

    Layout m_layout = Layout::Line;
    int m_count = 5;
    int m_axis = 0;
    float m_gap = 0.0f;
    float m_turn = 0.0f;
    float m_radius = 4.0f;
    int m_side = 0;
    bool m_turnWithCircle = true;
};

} // namespace

void registerRepeatTool(ToolManager& tools)
{
    tools.add(std::make_unique<RepeatTool>());
}

} // namespace rm::editor