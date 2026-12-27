// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/DocumentRenderer.h
//  Description: Retained document targets for interactive, material-backed surfaces.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"
#include <optional>
#include <string_view>

namespace Rml
{
class RenderInterface;
}

namespace rm
{

// The owning renderer and its current graphics context must outlive the associated Rml contexts.
// Update dirty documents before submitting the world frame. Slots persist across scene changes.
class DocumentRenderer
{
public:
    static constexpr uint32_t kSlotCount = 8;
    static constexpr uint32_t kMaxDimension = 2048;

    virtual ~DocumentRenderer() = default;
    [[nodiscard]] virtual Rml::RenderInterface& interface() = 0;

    // Supply top-down premultiplied RGBA from the current document sandbox.
    using ImageLoader = TextureData (*)(std::string_view);
    virtual void setImageLoader(ImageLoader loader) = 0;
    // Replace the active document's player.video frame. Empty data clears playback.
    virtual void updateVideo(const TextureData& frame) = 0;
    // Draw the latest FrameOutput::Texture image of `target` wherever a page uses the image guest.view, opaque and
    // upright. Nothing is drawn there while no target is set or it has not rendered.
    virtual void setView(std::optional<uint32_t> target) = 0;

    // On success, call Context::Render() followed by end(). No nested passes. The returned texture
    // is read-only, has bottom-left UV origin and retains its handle even when a slot is resized.
    [[nodiscard]] virtual TextureHandle begin(uint32_t slot, uint32_t width, uint32_t height) = 0;
    virtual void end() = 0;

    // Ready-to-use screen material, invalid until the slot has successfully begun rendering.
    [[nodiscard]] virtual MaterialHandle material(uint32_t slot) const = 0;
};

} // namespace rm
