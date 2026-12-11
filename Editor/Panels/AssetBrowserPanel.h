// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/AssetBrowserPanel.h
//  Description: The Asset Browser: the open project's assets by folder as tiles with thumbnails, the details and
//               problems of the selected one, and dragging assets and their parts into the Scene View and Inspector.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Engine/Core/Guid.h"
#include "Engine/Serialization/MaterialSerializer.h"

#include <cstdint>
#include <string>

namespace rm
{
class Renderer;
struct AssetRecord;
} // namespace rm

namespace rm::editor
{

struct EditorContext;
struct ResourceChoice;

class AssetBrowserPanel final : public IEditorPanel
{
public:
    AssetBrowserPanel(const Renderer& renderer, EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "assets"; }
    [[nodiscard]] const char* displayName() const override;
    void onImGui() override;

private:
    void drawFolders();
    void drawTiles();
    void drawTile(const AssetRecord& asset, float size);
    void drawDetails(const AssetRecord& asset);
    // The colour, image and sidedness of a user material; a change is written to its file as one undo step once the
    // control is let go.
    void drawMaterialEditor(const AssetRecord& asset);
    // Writes a .rmmat file with what the imported material `part` was made from and selects it once imported.
    void makeEditableCopy(const ResourceChoice& part);
    // The texture shown on an asset's tile, or 0 for a placeholder.
    [[nodiscard]] uint64_t thumbnail(const AssetRecord& asset);
    [[nodiscard]] bool failed(const AssetRecord& asset) const;

    const Renderer& m_renderer;
    EditorContext& m_context;
    // The folder whose assets are shown ("Assets/Models"); empty for every asset.
    std::string m_folder;
    Guid m_selected;
    // A new material file to select once it is imported (project-relative path); empty for none.
    std::string m_selectWhenImported;
    // The material file being edited: what the controls show, what the file holds, and the content hash it was read
    // at.
    Guid m_editedMaterial;
    MaterialFile m_material;
    MaterialFile m_savedMaterial;
    uint64_t m_editedHash = 0;
    bool m_materialReadable = false;
};

} // namespace rm::editor
