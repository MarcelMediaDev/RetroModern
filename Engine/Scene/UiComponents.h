// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/UiComponents.h
//  Description: Components of the game's interface: a canvas that holds it, a rectangle that places an element, and
//               the panel, image, text and button that draw. See Engine/UI for how they are laid out and drawn.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <string>

namespace rm
{

// How a canvas turns its reference height into pixels of the screen.
enum class UiScaleMode : uint8_t
{
    WholePixels, // the largest whole number of screen pixels per canvas pixel that fits: crisp, chunky pixels
    FitScreen,   // exactly the screen height divided by the reference height: any size, pixels may be uneven
};

// The root of an interface: everything below this object that has a UiRect is drawn over the game, in the canvas's
// own pixels. The object's Transform is not used.
struct UiCanvasComponent
{
    UiScaleMode scaleMode = UiScaleMode::WholePixels;
    int32_t referenceHeight = 240; // canvas pixels from the top of the screen to the bottom
    int32_t sortOrder = 0;         // canvases with a higher number are drawn over lower ones
    // Shows the Interactable prompt of what the player looks at ("[E] Open") unless this is off. One canvas with it
    // off turns the prompt off.
    bool interactionPrompt = true;
};

// Places an element inside its parent: the point `anchor` of the parent (0 is the left or top, 1 the right or
// bottom) is where the point `pivot` of this element goes, moved by (x, y) canvas pixels (y down).
struct UiRectComponent
{
    float anchorX = 0.5f;
    float anchorY = 0.5f;
    float pivotX = 0.5f;
    float pivotY = 0.5f;
    float x = 0.0f;
    float y = 0.0f;
    float width = 64.0f; // canvas pixels
    float height = 64.0f;
    bool stretch = false; // fills the parent, ignoring all of the above
};

// A box of one colour. Colours are linear, like everywhere in the editor; opacity 0 is invisible.
struct UiPanelComponent
{
    glm::vec3 color{0.0f};
    float opacity = 0.6f;
};

// A picture, scaled to the element's rectangle.
struct UiImageComponent
{
    Guid texture;
    glm::vec3 tint{1.0f}; // multiplied with the picture; white leaves it as it is
    float opacity = 1.0f;
    bool smooth = false; // blend between pixels when scaled instead of keeping them square
};

enum class UiTextAlign : uint8_t
{
    Left,
    Center,
    Right,
};

// Text inside the element's rectangle (lines are split at line breaks; nothing wraps or is cut off).
struct UiTextComponent
{
    std::string text = "Text";
    // A font imported into the project (.ttf, .otf); none draws with the built-in pixel font.
    Guid font;
    // Canvas pixels from the top of a line to the next. The built-in font uses multiples of 8, rounded to the nearest.
    float size = 8.0f;
    glm::vec3 color{1.0f};
    float opacity = 1.0f;
    UiTextAlign align = UiTextAlign::Center;
    bool shadow = true; // a dark copy one pixel down and to the right, which keeps text readable on any background
};

// A box that reacts to the mouse and tells its object's script (`onClick`) when it is clicked. It draws its own box in
// the colour of its state, so it needs no Panel; put a Text on the same object or below it for the label.
struct UiButtonComponent
{
    glm::vec3 color{0.03f, 0.04f, 0.09f};
    glm::vec3 hoverColor{0.08f, 0.1f, 0.22f};
    glm::vec3 pressedColor{0.01f, 0.015f, 0.04f};
    float opacity = 1.0f;
    bool interactable = true; // off: drawn faded and not clickable
};

} // namespace rm