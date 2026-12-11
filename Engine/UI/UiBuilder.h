// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/UI/UiBuilder.h
//  Description: Lays out the interface objects of a scene (canvases and the elements below them), finds what the mouse
//               does to its buttons and produces the rectangles the renderer draws over the game.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/FontFace.h"
#include "Engine/Core/Guid.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/UI/UiText.h"

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace rm
{

class GameObject;
class Renderer;
class ResourceRegistry;
class Scene;
struct FontResource;

// The mouse over the frame: its position in frame pixels from the top-left corner, and whether the left button is held.
struct UiMouse
{
    glm::vec2 position{0.0f};
    bool down = false;
};

struct UiFrameInput
{
    uint32_t width = 0; // the frame's size in pixels
    uint32_t height = 0;
    // Empty when the pointer is not over the frame or the game does not take it (not running, or the game holds the
    // mouse for the player): buttons then look idle and nothing is clicked.
    std::optional<UiMouse> mouse;
    // What the player can use ("Open"): shown as "[E] Open" unless a canvas turns the prompt off. Empty for nothing.
    std::string_view prompt;
    // Where the atlases of fonts are uploaded to, as the first frame needs them. Null draws text as plain rectangles,
    // for tests.
    Renderer* renderer = nullptr;
};

// Where an element was placed, for outlines in the editor.
struct UiElementRect
{
    Guid object;
    glm::vec4 rect{0.0f}; // x, y, width, height in frame pixels
};

struct UiFrame
{
    std::vector<UiQuad> quads;        // in drawing order, for FrameView::ui
    std::vector<UiElementRect> rects; // every canvas and every element with a UI Rect that was placed
    std::vector<Guid> clicks;         // buttons that were clicked in this frame (pressed and released on them)
    bool overButton = false;          // the mouse is over a button that can be clicked
};

class UiBuilder
{
public:
    // Builds the interface of the active objects of `scene`. Remembers which button the mouse went down on, so a
    // click is reported in the frame the mouse is released over the same button.
    [[nodiscard]] UiFrame build(Scene& scene, const ResourceRegistry& resources, const UiFrameInput& input);

private:
    // A project font drawn at one size.
    struct BakedFont
    {
        Guid font;
        uint32_t pixelHeight = 0;
        const void* source = nullptr; // the bytes it was drawn from, to tell when the font was imported again
        FontFace face;
        TextureHandle atlas;
        bool failed = false; // it could not be drawn or uploaded; the built-in font stands in
    };

    // What a Text is drawn with.
    struct TextChoice
    {
        TextStyle style;
        float shadowOffset = 0.0f; // in screen pixels; zero for no shadow
    };

    void uploadPixelFont(Renderer* renderer);
    // The font drawn at `pixelHeight` pixels (drawn and uploaded when it is first needed), or null when that failed.
    const BakedFont* bakedFont(const Guid& id, const FontResource& font, uint32_t pixelHeight, Renderer* renderer);
    TextChoice chooseText(const GameObject& object, const UiTextComponent& text, float scale,
                          const ResourceRegistry& resources, Renderer* renderer);

    TextureHandle m_pixelAtlas;
    std::vector<std::unique_ptr<BakedFont>> m_baked;
    Guid m_pressed; // the button the mouse went down on
    bool m_wasDown = false;
    // Objects that were reported to have UI components without a UI Rect, so each is reported once.
    std::unordered_set<Guid> m_reported;
};

} // namespace rm