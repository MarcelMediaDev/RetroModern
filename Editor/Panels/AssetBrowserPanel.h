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
    // The texture shown on an asset's tile, or 0 for a placeholder.
    [[nodiscard]] uint64_t thumbnail(const AssetRecord& asset);
    [[nodiscard]] bool failed(const AssetRecord& asset) const;

    const Renderer& m_renderer;
    EditorContext& m_context;
    // The folder whose assets are shown ("Assets/Models"); empty for every asset.
    std::string m_folder;
    Guid m_selected;
};

} // namespace rm::editor
