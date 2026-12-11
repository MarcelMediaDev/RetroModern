// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/AssetBrowserPanel.cpp
//  Description: Implementation of the Asset Browser panel.
// =====================================================================================================================

#include "Editor/Panels/AssetBrowserPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Assets/AssetCatalog.h"
#include "Editor/Commands/MaterialCommands.h"
#include "Editor/Scene/MaterialAssets.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"

#include <glm/common.hpp>
#include <glm/gtc/color_space.hpp>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace rm::editor
{

namespace
{

constexpr float kTileSizeInFonts = 6.0f;
constexpr float kFolderWidthInFonts = 11.0f;

const char* dragPayload(AssetType type)
{
    switch (type)
    {
    case AssetType::Geometry:
    case AssetType::Terrain:
        return nullptr;
    case AssetType::Texture:
        return payloadType(ResourceKind::Texture);
    case AssetType::Material:
        return payloadType(ResourceKind::Material);
    case AssetType::Audio:
        return payloadType(ResourceKind::Sound);
    case AssetType::Font:
        return payloadType(ResourceKind::Font);
    case AssetType::Model:
        return kModelPayload;
    }
    return nullptr;
}

const char* dragHint(AssetType type)
{
    switch (type)
    {
    case AssetType::Texture:
        return "Texture. Drag it onto a surface in the Scene View to make a material from it.";
    case AssetType::Model:
        return "Drag into the Scene View to add its objects to the scene.";
    case AssetType::Audio:
        return "Sound. Drag it onto the Sound field of an Audio Source in the Inspector.";
    case AssetType::Font:
        return "Font. Drag it onto the Font field of a UI Text in the Inspector.";
    case AssetType::Geometry:
        return "Editable shape, written by the editor. Select the object in the scene to change it.";
    case AssetType::Terrain:
        return "Terrain heights, written by the editor. Select the terrain in the scene to sculpt it.";
    case AssetType::Material:
        return "Material. Drag it onto a surface in the Scene View, or onto a material field in the Inspector.";
    }
    return "";
}

std::string audioSummary(const AudioInfo& audio)
{
    return std::format("{}, {}, {} Hz, {:.2f} s", toString(audio.encoding),
                       audio.channels == 1   ? std::string("mono")
                       : audio.channels == 2 ? std::string("stereo")
                                             : std::format("{} channels", audio.channels),
                       audio.sampleRate, audio.durationSeconds());
}

void dragSource(const char* payload, const Guid& id, std::string_view name)
{
    if (payload != nullptr && ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload(payload, &id, sizeof(Guid));
        ImGui::TextUnformatted(name.data(), name.data() + name.size());
        ImGui::EndDragDropSource();
    }
}

} // namespace

AssetBrowserPanel::AssetBrowserPanel(const Renderer& renderer, EditorContext& context)
    : m_renderer(renderer)
    , m_context(context)
{
}

const char* AssetBrowserPanel::displayName() const
{
    return panel_names::kAssets;
}

void AssetBrowserPanel::onImGui()
{
    const AssetDatabase& assets = m_context.assets;
    if (assets.assets().empty() && assets.problems().empty())
    {
        ImGui::TextColored(defaultTheme().colors.textMuted,
                           "No assets. Put images (.png, .jpg), models (.obj, .gltf, .glb) and sounds (.wav, .ogg) "
                           "in the project's Assets folder; they are imported when the project opens.");
        return;
    }
    const float folderWidth = ImGui::GetFontSize() * kFolderWidthInFonts;
    if (ImGui::BeginChild("folders", ImVec2(folderWidth, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX))
    {
        drawFolders();
    }
    ImGui::EndChild();
    ImGui::SameLine();
    if (ImGui::BeginChild("content"))
    {
        drawTiles();
    }
    ImGui::EndChild();
}

void AssetBrowserPanel::drawFolders()
{
    if (ImGui::Selectable("All assets", m_folder.empty()))
    {
        m_folder.clear();
    }
    for (const std::string& folder : assetFolders(m_context.assets))
    {
        const auto depth = static_cast<float>(std::ranges::count(folder, '/'));
        ImGui::Indent(depth * ImGui::GetStyle().IndentSpacing + 1.0f);
        const std::string label = std::format("{}##{}", assetFileName(folder), folder);
        if (ImGui::Selectable(label.c_str(), m_folder == folder))
        {
            m_folder = folder;
        }
        ImGui::Unindent(depth * ImGui::GetStyle().IndentSpacing + 1.0f);
    }
}

void AssetBrowserPanel::drawTiles()
{
    const EditorTheme& theme = defaultTheme();
    const AssetDatabase& assets = m_context.assets;
    if (const std::vector<AssetProblem>& problems = assets.problems(); !problems.empty())
    {
        ImGui::TextColored(theme.colors.warning, "%zu %s", problems.size(),
                           problems.size() == 1 ? "problem" : "problems");
        if (ImGui::BeginItemTooltip())
        {
            for (const AssetProblem& problem : problems)
            {
                ImGui::Text("%s: %s", problem.path.c_str(), problem.message.c_str());
            }
            ImGui::EndTooltip();
        }
    }

    if (!m_context.projectRoot.empty())
    {
        if (ImGui::Button("New Material"))
        {
            const Result<std::string> path = createMaterialFile(m_context.projectRoot, "New Material", MaterialFile{});
            if (path)
            {
                m_selectWhenImported = *path;
                m_context.requestAssetRefresh();
            }
            else
            {
                RM_LOG_ERROR("Editor", "Could not create a material: {}", path.error().message);
            }
        }
        ImGui::SetItemTooltip(
            "Make a new material in Assets/Materials. Choose its colour and image below, then drag it "
            "onto a surface in the Scene View.");
    }
    if (!m_selectWhenImported.empty())
    {
        if (const AssetRecord* created = assets.findByPath(m_selectWhenImported); created != nullptr)
        {
            m_selected = created->id;
            m_selectWhenImported.clear();
        }
    }

    const AssetRecord* selected = assets.find(m_selected);
    const float detailLines = selected != nullptr && selected->type == AssetType::Material ? 14.0f : 9.0f;
    const float detailsHeight = selected != nullptr ? ImGui::GetTextLineHeightWithSpacing() * detailLines : 0.0f;
    if (ImGui::BeginChild("tiles", ImVec2(0.0f, -detailsHeight)))
    {
        const float size = ImGui::GetFontSize() * kTileSizeInFonts;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const int columns =
            std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + spacing) / (size + spacing)));
        int column = 0;
        for (const AssetRecord& asset : assets.assets())
        {
            if (!m_folder.empty() && assetFolder(asset.path) != m_folder)
            {
                continue;
            }
            if (column != 0)
            {
                ImGui::SameLine();
            }
            drawTile(asset, size);
            column = (column + 1) % columns;
        }
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
        {
            m_selected = Guid();
        }
    }
    ImGui::EndChild();
    if (selected != nullptr)
    {
        ImGui::Separator();
        if (ImGui::BeginChild("details"))
        {
            drawDetails(*selected);
        }
        ImGui::EndChild();
    }
}

void AssetBrowserPanel::drawTile(const AssetRecord& asset, float size)
{
    const EditorTheme& theme = defaultTheme();
    const std::string_view name = assetFileName(asset.path);
    const float lineHeight = ImGui::GetTextLineHeightWithSpacing();
    ImGui::PushID(asset.path.c_str());
    const ImVec2 topLeft = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("tile", ImVec2(size, size + lineHeight));
    const bool hovered = ImGui::IsItemHovered();
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        m_selected = asset.id;
    }
    dragSource(dragPayload(asset.type), asset.id, name);
    ImGui::SetItemTooltip("%s\n%s", asset.path.c_str(),
                          failed(asset) ? "Could not be imported; see the details." : dragHint(asset.type));

    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const ImVec2 imageMax(topLeft.x + size, topLeft.y + size);
    const bool isSelected = asset.id == m_selected;
    const ImVec4& background = isSelected ? theme.colors.accent
                               : hovered  ? theme.colors.surfaceHover
                                          : theme.colors.surface;
    drawList.AddRectFilled(topLeft, ImVec2(imageMax.x, imageMax.y + lineHeight), ImGui::GetColorU32(background));
    const float inset = 3.0f;
    const ImVec2 imageMin(topLeft.x + inset, topLeft.y + inset);
    const ImVec2 imageEnd(imageMax.x - inset, imageMax.y - inset);
    if (const uint64_t texture = thumbnail(asset); texture != 0)
    {
        // Texture rows start at the bottom; ImGui's start at the top.
        drawList.AddImage(ImTextureRef(static_cast<ImTextureID>(texture)), imageMin, imageEnd, ImVec2(0.0f, 1.0f),
                          ImVec2(1.0f, 0.0f));
    }
    else
    {
        std::string label(toString(asset.type));
        if (const AudioInfo* audio = m_context.assets.findAudio(asset.id); audio != nullptr)
        {
            label = std::format("{}\n{:.1f} s", toString(audio->encoding), audio->durationSeconds());
        }
        const ImVec2 labelSize = ImGui::CalcTextSize(label.c_str());
        drawList.AddText(ImVec2(topLeft.x + (size - labelSize.x) * 0.5f, topLeft.y + (size - labelSize.y) * 0.5f),
                         ImGui::GetColorU32(theme.colors.textMuted), label.c_str());
    }
    if (failed(asset))
    {
        drawList.AddRect(topLeft, ImVec2(imageMax.x, imageMax.y + lineHeight), ImGui::GetColorU32(theme.colors.error),
                         0.0f, 0, 2.0f);
    }
    // The name, cut off at the tile's edge.
    drawList.PushClipRect(ImVec2(topLeft.x + inset, imageMax.y), ImVec2(imageMax.x - inset, imageMax.y + lineHeight),
                          true);
    drawList.AddText(ImVec2(topLeft.x + inset, imageMax.y), ImGui::GetColorU32(theme.colors.text), name.data(),
                     name.data() + name.size());
    drawList.PopClipRect();
    ImGui::PopID();
}

void AssetBrowserPanel::drawDetails(const AssetRecord& asset)
{
    const EditorTheme& theme = defaultTheme();
    const std::string name(assetFileName(asset.path));
    ImGui::TextUnformatted(name.c_str());
    ImGui::SameLine();
    ImGui::TextColored(theme.colors.textMuted, "%s, %s", std::string(toString(asset.type)).c_str(), asset.path.c_str());
    ImGui::TextColored(theme.colors.textMuted, "GUID %s", asset.id.toString().c_str());
    if (const AudioInfo* audio = m_context.assets.findAudio(asset.id); audio != nullptr)
    {
        ImGui::TextUnformatted(audioSummary(*audio).c_str());
    }
    for (const AssetProblem& problem : m_context.assets.problems())
    {
        if (problem.path == asset.path)
        {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextColored(theme.colors.error, "%s", problem.message.c_str());
            ImGui::PopTextWrapPos();
        }
    }
    const std::vector<AssetDependency> dependencies = m_context.assets.dependencies(asset.id);
    if (!dependencies.empty())
    {
        ImGui::TextColored(theme.colors.textMuted, "Uses (imported again when one changes):");
        for (const AssetDependency& dependency : dependencies)
        {
            if (dependency.found)
            {
                ImGui::BulletText("%s", dependency.path.c_str());
            }
            else
            {
                ImGui::Bullet();
                ImGui::TextColored(theme.colors.error, "%s (missing)", dependency.path.c_str());
            }
        }
    }
    if (asset.type == AssetType::Material)
    {
        drawMaterialEditor(asset);
        return;
    }
    if (asset.type != AssetType::Model || m_context.assets.findModel(asset.id) == nullptr)
    {
        return;
    }
    ImGui::TextColored(theme.colors.textMuted, "Parts: drag a shape or material onto its field in the Inspector.");
    constexpr std::array kKinds{ResourceKind::Mesh, ResourceKind::Material, ResourceKind::Texture};
    constexpr std::array kKindNames{"Shape", "Material", "Texture"};
    for (std::size_t kind = 0; kind < kKinds.size(); ++kind)
    {
        for (const ResourceChoice& part : assetParts(asset, kKinds[kind], m_context.resources))
        {
            const std::string label = std::format("{}  {}##{}", kKindNames[kind], part.name, part.id.toString());
            const bool copyable = kKinds[kind] == ResourceKind::Material && !m_context.projectRoot.empty();
            ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_None,
                              ImVec2(copyable ? ImGui::GetContentRegionAvail().x * 0.6f : 0.0f, 0.0f));
            if (kKinds[kind] != ResourceKind::Texture)
            {
                dragSource(payloadType(kKinds[kind]), part.id, part.name);
            }
            if (copyable)
            {
                ImGui::SameLine();
                ImGui::PushID(part.id.toString().c_str());
                if (ImGui::SmallButton("Make editable copy"))
                {
                    makeEditableCopy(part);
                }
                ImGui::PopID();
                ImGui::SetItemTooltip("Imported materials cannot be changed. This makes a material in Assets/Materials "
                                      "with the same colour and image that you can edit, then selects it.");
            }
        }
    }
}

void AssetBrowserPanel::drawMaterialEditor(const AssetRecord& asset)
{
    const std::filesystem::path file = m_context.projectRoot / pathFromUtf8(asset.path);
    // Read again when another material is selected, or when the file changed (an undo) while nothing is pending.
    if (m_editedMaterial != asset.id || (m_editedHash != asset.contentHash && m_material == m_savedMaterial))
    {
        const Result<MaterialFile> loaded = loadMaterial(file);
        m_materialReadable = loaded.has_value();
        m_material = loaded.value_or(MaterialFile{});
        m_savedMaterial = m_material;
        m_editedMaterial = asset.id;
        m_editedHash = asset.contentHash;
    }
    if (!m_materialReadable)
    {
        ImGui::TextColored(defaultTheme().colors.error, "The material file cannot be read, so it cannot be edited.");
        return;
    }
    ImGui::ColorEdit3("Colour", &m_material.baseColor.x);
    ImGui::SetItemTooltip("Tints the image, or colours the whole surface when there is no image.");

    const AssetRecord* image = m_context.assets.find(m_material.texture);
    const std::string current = !m_material.texture.isValid() ? std::string("None")
                                : image != nullptr            ? std::string(assetFileName(image->path))
                                                              : std::string("A model's texture");
    if (ImGui::BeginCombo("Image", current.c_str()))
    {
        if (ImGui::Selectable("None", !m_material.texture.isValid()))
        {
            m_material.texture = Guid();
        }
        for (const AssetRecord& candidate : m_context.assets.assets())
        {
            if (candidate.type == AssetType::Texture &&
                ImGui::Selectable(candidate.path.c_str(), candidate.id == m_material.texture))
            {
                m_material.texture = candidate.id;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip(
        "The picture drawn on the surface. Put images (.png, .jpg) in the Assets folder to list them.");
    ImGui::Checkbox("Both sides", &m_material.doubleSided);
    ImGui::SetItemTooltip("Draw the back of every face too. Use it for leaves, fences and paper-thin shapes.");

    // A colour drag is written once, when it is let go, as one undo step.
    if (m_material != m_savedMaterial && !ImGui::IsAnyItemActive())
    {
        m_context.history.endEdit();
        m_context.history.execute(std::make_unique<EditMaterialCommand>(
            file, m_savedMaterial, m_material, [&context = m_context] { context.requestAssetRefresh(); }));
        m_context.history.endEdit();
        m_savedMaterial = m_material;
    }
}

void AssetBrowserPanel::makeEditableCopy(const ResourceChoice& part)
{
    const MaterialDescription* imported = m_context.assets.findMaterialDescription(part.id);
    if (imported == nullptr)
    {
        return;
    }
    const glm::vec3 colour = glm::convertLinearToSRGB(glm::clamp(glm::vec3(imported->baseColor), 0.0f, 1.0f));
    const MaterialFile copy{.baseColor = colour, .texture = imported->texture, .doubleSided = imported->doubleSided};
    const Result<std::string> path = createMaterialFile(m_context.projectRoot, part.name, copy);
    if (!path)
    {
        RM_LOG_ERROR("Editor", "Could not copy the material {}: {}", part.name, path.error().message);
        return;
    }
    m_selectWhenImported = *path;
    m_context.requestAssetRefresh();
}

uint64_t AssetBrowserPanel::thumbnail(const AssetRecord& asset)
{
    switch (asset.type)
    {
    case AssetType::Texture:
        return m_renderer.previewTexture(m_context.resources.findTexture(asset.id));
    case AssetType::Model:
        return m_context.assets.findModel(asset.id) != nullptr
                   ? m_context.thumbnails.modelThumbnail(asset.id, m_renderer)
                   : 0;
    case AssetType::Material:
        return m_context.thumbnails.modelThumbnail(asset.id, m_renderer);
    case AssetType::Audio:
    case AssetType::Font:
    case AssetType::Geometry:
    case AssetType::Terrain:
        return 0;
    }
    return 0;
}

bool AssetBrowserPanel::failed(const AssetRecord& asset) const
{
    return std::ranges::any_of(
        m_context.assets.problems(), [&](const AssetProblem& problem)
        { return problem.path == asset.path && problem.kind == AssetProblemKind::ImportFailed; });
}

} // namespace rm::editor
