// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Inspector/ScriptDrawer.cpp
//  Description: Implementation of the Script component's inspector drawer.
// =====================================================================================================================

#include "Editor/Inspector/ScriptDrawer.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Inspector/PropertyEditor.h"
#include "Editor/UI/Theme.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scripting/ScriptInfo.h"
#include "Engine/Scripting/VisualGraph.h"
#include "Engine/Scripting/VisualGraphNodes.h"
#include "Engine/Serialization/VisualGraphSerializer.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <chrono>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr std::size_t kMaxTextLength = 256;

// What a script file declares, read again when the file changes, as reading it runs it.
struct CachedInfo
{
    std::filesystem::file_time_type modified;
    Result<ScriptInfo> info;
};
std::unordered_map<std::string, CachedInfo> g_infos;

// The name typed for a new script, kept while the popup is open.
std::array<char, 64> g_newScriptName{};

const Result<ScriptInfo>& scriptInfo(const std::filesystem::path& root, const std::string& script)
{
    std::filesystem::file_time_type modified{};
    if (const Result<std::filesystem::path> file = resolveScriptPath(root, script))
    {
        std::error_code error;
        modified = std::filesystem::last_write_time(*file, error);
    }
    const std::string key = pathToUtf8(root) + "|" + script;
    auto found = g_infos.find(key);
    if (found == g_infos.end() || found->second.modified != modified)
    {
        found = g_infos.insert_or_assign(key, CachedInfo{modified, readScriptInfo(root, script)}).first;
    }
    return found->second.info;
}

// The script's path as shown: below the scripts folder.
std::string shortName(const std::string& script)
{
    const std::string prefix = std::string(kScriptFolder) + "/";
    return script.starts_with(prefix) ? script.substr(prefix.size()) : script;
}

// Every script file (Lua or visual) of the project's scripts folder as project-relative paths with forward slashes,
// sorted.
std::vector<std::string> listScripts(const std::filesystem::path& root)
{
    std::vector<std::string> scripts;
    std::error_code error;
    const std::filesystem::path folder = root / std::string(kScriptFolder);
    for (std::filesystem::recursive_directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
    {
        if (it->is_regular_file(error) &&
            (it->path().extension() == ".lua" || it->path().extension() == kGraphExtension))
        {
            scripts.push_back(pathToUtf8(std::filesystem::relative(it->path(), root, error).generic_string()));
        }
    }
    std::ranges::sort(scripts);
    return scripts;
}

bool validScriptName(const std::string& name)
{
    return !name.empty() &&
           std::ranges::all_of(name, [](unsigned char c) { return std::isalnum(c) != 0 || c == '_' || c == '-'; });
}

bool isGraph(const std::string& script)
{
    return script.ends_with(kGraphExtension);
}

// A visual script that prints a line when the object starts.
VisualGraph graphTemplate()
{
    VisualGraph graph;
    int32_t start = 0;
    int32_t print = 0;
    [[maybe_unused]] const bool addedStart = addNode(graph, "event.start", 0.0f, 0.0f, start);
    [[maybe_unused]] const bool addedPrint = addNode(graph, "debug.print", 220.0f, 0.0f, print);
    graph.findNode(print)->values["message"] = std::string("Hello from a visual script");
    graph.links.push_back({start, "then", print, "in"});
    return graph;
}

std::string scriptTemplate(const std::string& name)
{
    return std::format("-- {0}.lua\n"
                       "-- Give an object the Script component and pick this file to run it. The file is read when you "
                       "press Play.\n"
                       "local Script = {{\n"
                       "    -- Settings shown in the Inspector; an object can set its own value for each.\n"
                       "    properties = {{\n"
                       "        speed = 1.0,\n"
                       "    }},\n"
                       "}}\n"
                       "\n"
                       "function Script:onStart()\n"
                       "    print(self.gameObject.name .. \" started\")\n"
                       "end\n"
                       "\n"
                       "function Script:onUpdate(dt)\n"
                       "    local transform = self.gameObject:getTransform()\n"
                       "    transform.position = transform.position + Vec3(0, self.properties.speed * dt, 0)\n"
                       "end\n"
                       "\n"
                       "return Script\n",
                       name);
}

// Sets the script of every inspected object, and clears the settings, which belong to the old script.
void chooseScript(const ComponentDrawContext& context, const std::string& script)
{
    EditorContext& editor = context.editor;
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const GameObject& object : context.objects)
    {
        const ScriptComponent& before = object.getComponent<ScriptComponent>();
        if (before.script == script)
        {
            continue;
        }
        commands.push_back(std::make_unique<SetPropertiesCommand>(
            editor.scene, editor.components, object.guid(), context.component.type.name,
            std::vector{PropertyChange{"script", before.script, script},
                        PropertyChange{"values", before.values, ValueTable{}}}));
    }
    if (commands.empty())
    {
        return;
    }
    editor.history.endEdit();
    if (commands.size() == 1)
    {
        editor.history.execute(std::move(commands.front()));
    }
    else
    {
        editor.history.execute(std::make_unique<CommandGroup>(std::format("Set Script of {} Objects", commands.size()),
                                                              std::move(commands)));
    }
    editor.history.endEdit();
}

// Writes Scripts/Lua/<name>.lua (or .rmgraph for a visual script) from the template, then uses it. Reports why it
// could not.
void createScript(const ComponentDrawContext& context, const std::string& name, bool visual)
{
    EditorContext& editor = context.editor;
    const std::string script =
        std::format("{}/{}{}", kScriptFolder, name, visual ? std::string(kGraphExtension) : std::string(".lua"));
    const Result<std::filesystem::path> file = resolveScriptPath(editor.projectRoot, script);
    if (!file)
    {
        RM_LOG_ERROR("Editor", "Could not create the script: {}", file.error().message);
        return;
    }
    if (std::filesystem::exists(*file))
    {
        RM_LOG_ERROR("Editor", "There is already a script named '{}'", name);
        return;
    }
    std::error_code error;
    std::filesystem::create_directories(file->parent_path(), error);
    if (const Result<void> written =
            visual ? saveGraph(*file, graphTemplate()) : writeTextFileAtomically(*file, scriptTemplate(name));
        !written)
    {
        RM_LOG_ERROR("Editor", "Could not create the script: {}", written.error().message);
        return;
    }
    RM_LOG_INFO("Editor", "Created {}", pathToUtf8(*file));
    chooseScript(context, script);
    if (visual)
    {
        editor.graphToOpen = script;
    }
}

// The popup that asks for the name of a new script and makes it. `visual` picks a visual script.
void drawNewScriptPopup(const ComponentDrawContext& context, const char* popup, bool visual)
{
    if (!ImGui::BeginPopup(popup))
    {
        return;
    }
    ImGui::TextUnformatted("Name of the new script");
    if (ImGui::IsWindowAppearing())
    {
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
    const bool submitted = ImGui::InputText("##name", g_newScriptName.data(), g_newScriptName.size(),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
    const std::string name = g_newScriptName.data();
    const bool valid = validScriptName(name);
    if (!name.empty() && !valid)
    {
        ImGui::TextColored(defaultTheme().colors.error, "Use letters, digits, _ and - only");
    }
    ImGui::BeginDisabled(!valid);
    const bool create = ImGui::Button("Create");
    ImGui::EndDisabled();
    if (valid && (create || submitted))
    {
        createScript(context, name, visual);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void drawScriptPicker(const ComponentDrawContext& context, const ScriptComponent& active, bool mixed)
{
    const EditorContext& editor = context.editor;
    PropertyEditor::beginRow("Script",
                             "A Lua file or a visual script in the project's Scripts/Lua folder. It is read when you "
                             "press Play.");
    if (editor.projectRoot.empty())
    {
        ImGui::TextColored(defaultTheme().colors.textMuted, "Open a project to use scripts");
        return;
    }
    const std::string preview =
        mixed ? "Different scripts" : (active.script.empty() ? std::string("(None)") : shortName(active.script));
    if (ImGui::BeginCombo("##script", preview.c_str()))
    {
        if (ImGui::Selectable("(None)", !mixed && active.script.empty()))
        {
            chooseScript(context, "");
        }
        for (const std::string& script : listScripts(editor.projectRoot))
        {
            if (ImGui::Selectable(shortName(script).c_str(), !mixed && script == active.script))
            {
                chooseScript(context, script);
            }
        }
        ImGui::EndCombo();
    }

    PropertyEditor::beginRow("", "");
    if (!mixed && isGraph(active.script))
    {
        if (ImGui::Button("Edit Visual Script", ImVec2(-FLT_MIN, 0.0f)))
        {
            context.editor.graphToOpen = active.script;
        }
        ImGui::SetItemTooltip("Open the graph in the Visual Script panel.");
    }
    else
    {
        const bool openable = !mixed && !active.script.empty() && editor.platform != nullptr;
        ImGui::BeginDisabled(!openable);
        if (ImGui::Button("Open in Editor", ImVec2(-FLT_MIN, 0.0f)))
        {
            if (const Result<std::filesystem::path> file = resolveScriptPath(editor.projectRoot, active.script))
            {
                [[maybe_unused]] const bool opened = editor.platform->openFileWithDefaultProgram(*file);
            }
        }
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Open the script in the program your system uses for Lua files. Save it there, then "
                              "press Reload Scripts while playing, or Play again.");
    }
    PropertyEditor::beginRow("", "");
    if (ImGui::Button("New Script...", ImVec2(-FLT_MIN, 0.0f)))
    {
        g_newScriptName.fill('\0');
        ImGui::OpenPopup("new script");
    }
    ImGui::SetItemTooltip("Make a Lua file from a template in the project's Scripts/Lua folder and use it.");
    PropertyEditor::beginRow("", "");
    if (ImGui::Button("New Visual Script...", ImVec2(-FLT_MIN, 0.0f)))
    {
        g_newScriptName.fill('\0');
        ImGui::OpenPopup("new graph");
    }
    ImGui::SetItemTooltip("Make a visual script (a graph of nodes that becomes Lua) in the project's Scripts/Lua "
                          "folder, use it and open it in the Visual Script panel.");
    drawNewScriptPopup(context, "new script", false);
    drawNewScriptPopup(context, "new graph", true);
}

// One row for a setting. Returns the edited value when it changed, and whether the change continues an edit (a drag or
// typing) rather than being one step on its own.
struct SettingEdit
{
    TableValue value;
    bool continuous = false;
};

std::optional<SettingEdit> drawSetting(const std::string& name, const TableValue& shown)
{
    PropertyEditor::beginRow(name, "A setting of the script; it is this object's own value.");
    ImGui::PushID(name.c_str());
    std::optional<SettingEdit> edit;
    if (const bool* flag = std::get_if<bool>(&shown))
    {
        bool value = *flag;
        if (ImGui::Checkbox("##value", &value))
        {
            edit = SettingEdit{value, false};
        }
    }
    else if (const double* number = std::get_if<double>(&shown))
    {
        double value = *number;
        if (ImGui::DragScalar("##value", ImGuiDataType_Double, &value, 0.05f))
        {
            edit = SettingEdit{value, true};
        }
    }
    else
    {
        std::array<char, kMaxTextLength> buffer{};
        const std::string& text = std::get<std::string>(shown);
        std::copy_n(text.begin(), std::min(text.size(), buffer.size() - 1), buffer.begin());
        if (ImGui::InputText("##value", buffer.data(), buffer.size()))
        {
            edit = SettingEdit{std::string(buffer.data()), true};
        }
    }
    ImGui::PopID();
    return edit;
}

// The settings of the object's script, as the script declares them with the object's values on top; one row each.
void drawSettings(const ComponentDrawContext& context, const GameObject& object, const ScriptInfo& info)
{
    EditorContext& editor = context.editor;
    const ValueTable& stored = object.getComponent<ScriptComponent>().values;
    if (info.properties.empty())
    {
        PropertyEditor::beginRow("Settings", "");
        ImGui::TextColored(defaultTheme().colors.textMuted, "The script declares none");
        ImGui::SetItemTooltip("List them in the script's `properties` table to show them here.");
        return;
    }
    for (const ScriptProperty& declared : info.properties)
    {
        TableValue shown = declared.defaultValue;
        if (const auto found = stored.find(declared.name);
            found != stored.end() && found->second.index() == shown.index())
        {
            shown = found->second;
        }
        const std::optional<SettingEdit> edit = drawSetting(declared.name, shown);
        if (ImGui::IsItemActivated())
        {
            editor.history.endEdit();
        }
        if (edit)
        {
            ValueTable after = stored;
            after[declared.name] = edit->value;
            editor.history.execute(std::make_unique<SetPropertiesCommand>(
                editor.scene, editor.components, object.guid(), context.component.type.name,
                std::vector{PropertyChange{"values", stored, std::move(after)}}));
            if (!edit->continuous)
            {
                editor.history.endEdit();
            }
        }
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            editor.history.endEdit();
        }
    }
}

} // namespace

void drawScript(const ComponentDrawContext& context)
{
    const GameObject active = context.objects.back();
    const ScriptComponent& component = active.getComponent<ScriptComponent>();
    const bool mixed =
        std::ranges::any_of(context.objects, [&](const GameObject& object)
                            { return object.getComponent<ScriptComponent>().script != component.script; });
    drawScriptPicker(context, component, mixed);
    if (mixed || component.script.empty() || context.editor.projectRoot.empty())
    {
        return;
    }
    if (context.objects.size() > 1)
    {
        PropertyEditor::beginRow("Settings", "");
        ImGui::TextColored(defaultTheme().colors.textMuted, "Select one object to edit its settings");
        return;
    }
    const Result<ScriptInfo>& info = scriptInfo(context.editor.projectRoot, component.script);
    if (!info)
    {
        PropertyEditor::beginRow("Problem", "The script is checked each time its file changes.");
        ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.error);
        ImGui::TextWrapped("%s", info.error().message.c_str());
        ImGui::PopStyleColor();
        return;
    }
    drawSettings(context, active, *info);
}

} // namespace rm::editor