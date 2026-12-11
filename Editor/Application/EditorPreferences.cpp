// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Application/EditorPreferences.cpp
//  Description: Implementation of the saved editor settings.
// =====================================================================================================================
#include "Editor/Application/EditorPreferences.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/RenderPresets.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr int kVersion = 1;

// Tool ids, comma separated.
std::string joined(const std::vector<std::string>& ids)
{
    std::string text;
    for (const std::string& id : ids)
    {
        text += text.empty() ? id : "," + id;
    }
    return text;
}

std::vector<std::string> split(std::string_view text)
{
    std::vector<std::string> ids;
    while (!text.empty())
    {
        const std::size_t comma = std::min(text.find(','), text.size());
        if (comma > 0)
        {
            ids.emplace_back(text.substr(0, comma));
        }
        text.remove_prefix(std::min(comma + 1, text.size()));
    }
    return ids;
}

std::string describe(const GizmoSettings& gizmo, const PlaceSettings& place, const ui::Guidance& guidance,
                     std::size_t renderPreset)
{
    return std::format("version={}\nsnap={}\nmoveStep={}\nrotateStep={}\nscaleStep={}\nlocalSpace={}\nsurfaceSnap={}\n"
                       "alignToSurface={}\nobjectSnap={}\nplaceSnapToGrid={}\nplaceGridSize={}\nmoreSettingsOpen={}\n",
                       kVersion, gizmo.snap ? 1 : 0, gizmo.moveStep, gizmo.rotateStepDegrees, gizmo.scaleStep,
                       gizmo.space == GizmoSpace::Local ? 1 : 0, gizmo.surfaceSnap ? 1 : 0,
                       gizmo.alignToSurface ? 1 : 0, gizmo.objectSnap ? 1 : 0, place.snapToGrid ? 1 : 0, place.gridSize,
                       guidance.moreSettingsOpen ? 1 : 0) +
           std::format("dismissedHints={}\nrenderPreset={}\n", joined(guidance.dismissedHints),
                       renderPresets()[renderPreset].name);
}

bool readFloat(std::string_view text, float& value, float minimum, float maximum)
{
    float parsed = 0.0f;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (error != std::errc() || end != text.data() + text.size() || !(parsed >= minimum && parsed <= maximum))
    {
        return false;
    }
    value = parsed;
    return true;
}

void readFlag(std::string_view text, bool& value)
{
    if (text == "0" || text == "1")
    {
        value = text == "1";
    }
}

} // namespace

void EditorPreferences::load(const std::filesystem::path& file, GizmoSettings& gizmo, PlaceSettings& place,
                             ui::Guidance& guidance, std::size_t& renderPreset)
{
    m_file = file;
    m_saved.clear();
    if (file.empty())
    {
        return;
    }
    const Result<std::string> text = readTextFile(file);
    if (!text)
    {
        if (text.error().code != ErrorCode::NotFound)
        {
            RM_LOG_WARN("Editor", "Cannot read the editor settings: {}", text.error().message);
        }
        m_saved = describe(gizmo, place, guidance, renderPreset);
        return;
    }
    std::string_view rest = *text;
    while (!rest.empty())
    {
        const std::size_t end = std::min(rest.find('\n'), rest.size());
        std::string_view line = rest.substr(0, end);
        rest.remove_prefix(std::min(end + 1, rest.size()));
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string_view::npos)
        {
            continue;
        }
        const std::string_view name = line.substr(0, equals);
        const std::string_view value = line.substr(equals + 1);
        if (name == "snap")
        {
            readFlag(value, gizmo.snap);
        }
        else if (name == "moveStep")
        {
            readFloat(value, gizmo.moveStep, 0.001f, 1000.0f);
        }
        else if (name == "rotateStep")
        {
            readFloat(value, gizmo.rotateStepDegrees, 0.1f, 180.0f);
        }
        else if (name == "scaleStep")
        {
            readFloat(value, gizmo.scaleStep, 0.001f, 100.0f);
        }
        else if (name == "localSpace")
        {
            bool local = gizmo.space == GizmoSpace::Local;
            readFlag(value, local);
            gizmo.space = local ? GizmoSpace::Local : GizmoSpace::World;
        }
        else if (name == "surfaceSnap")
        {
            readFlag(value, gizmo.surfaceSnap);
        }
        else if (name == "alignToSurface")
        {
            readFlag(value, gizmo.alignToSurface);
        }
        else if (name == "objectSnap")
        {
            readFlag(value, gizmo.objectSnap);
        }
        else if (name == "placeSnapToGrid")
        {
            readFlag(value, place.snapToGrid);
        }
        else if (name == "placeGridSize")
        {
            readFloat(value, place.gridSize, 0.01f, 1000.0f);
        }
        else if (name == "moreSettingsOpen")
        {
            readFlag(value, guidance.moreSettingsOpen);
        }
        else if (name == "dismissedHints")
        {
            guidance.dismissedHints = split(value);
        }
        else if (name == "renderPreset")
        {
            // By name, so adding a preset does not change what a saved choice means.
            const std::span<const RenderPresetInfo> presets = renderPresets();
            if (const auto found = std::ranges::find(presets, value, &RenderPresetInfo::name); found != presets.end())
            {
                renderPreset = static_cast<std::size_t>(found - presets.begin());
            }
        }
    }
    m_saved = describe(gizmo, place, guidance, renderPreset);
}

void EditorPreferences::saveIfChanged(const GizmoSettings& gizmo, const PlaceSettings& place,
                                      const ui::Guidance& guidance, std::size_t renderPreset)
{
    if (m_file.empty())
    {
        return;
    }
    std::string text = describe(gizmo, place, guidance, renderPreset);
    if (text == m_saved)
    {
        return;
    }
    if (const Result<void> written = writeTextFileAtomically(m_file, text); !written)
    {
        RM_LOG_WARN("Editor", "Cannot save the editor settings: {}", written.error().message);
    }
    m_saved = std::move(text); // also after a failure, so the warning is not repeated every frame
}

} // namespace rm::editor