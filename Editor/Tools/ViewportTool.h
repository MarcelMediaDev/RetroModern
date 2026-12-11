// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/ViewportTool.h
//  Description: The interface of the tools that work in the Scene View, and the plain data they receive.
// =====================================================================================================================

#pragma once

#include "Editor/Viewport/Gizmo.h"
#include "Editor/Viewport/Picking.h"

#include <glm/vec2.hpp>

#include <cstdint>
#include <optional>
#include <string_view>

namespace rm::editor
{

struct EditorContext;
class ViewportOverlay;

// What the Scene View tells a tool each frame. Plain data, so tools can be tested by feeding sequences of it.
struct ViewportInput
{
    glm::vec2 pointer{0.0f};    // pixels in the view, origin top-left
    std::optional<Ray> ray;     // from the camera through the pointer; empty while the pointer is off the image
    bool leftPressed = false;   // went down this frame
    bool leftDown = false;      // is down
    bool leftReleased = false;  // went up this frame
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
    bool escapePressed = false;
    bool enterPressed = false;
    bool endPressed = false;
    bool rotateLeftPressed = false;  // [
    bool rotateRightPressed = false; // ]
};

// Where the view is on screen: what a tool needs to project points and to size things in pixels.
struct ViewportView
{
    uint32_t width = 0;
    uint32_t height = 0;
};

struct ToolContext
{
    EditorContext& editor;
    ViewportView view;
};

class IViewportTool
{
public:
    virtual ~IViewportTool() = default;

    // Stable name, e.g. "move". Used to find the tool and to save the last tool.
    [[nodiscard]] virtual std::string_view id() const = 0;
    [[nodiscard]] virtual const char* displayName() const = 0;
    // What the tool is for, in plain words (a toolbar tooltip).
    [[nodiscard]] virtual const char* tooltip() const = 0;
    // One sentence telling what the mouse and keys do right now, shown at the bottom of the Scene View.
    [[nodiscard]] virtual const char* hint() const = 0;
    // An upper-case letter that switches to the tool, or 0.
    [[nodiscard]] virtual char shortcut() const { return 0; }

    // The transform gizmo the tool shows on the selection, if any.
    [[nodiscard]] virtual std::optional<GizmoOperation> gizmo() const { return std::nullopt; }
    // Whether a click in the view selects the object under the pointer. Tools that use clicks themselves return false.
    [[nodiscard]] virtual bool selectsOnClick() const { return true; }

    virtual void onActivate(EditorContext& /*editor*/) {}
    virtual void onDeactivate(EditorContext& /*editor*/) {}
    // Called every frame the Scene View is shown while editing (not playing). `leftPressed` and the key presses are
    // only set when the mouse is free for a new action: over the view, not navigating and not on a gizmo handle.
    virtual void onInput(ToolContext& /*context*/, const ViewportInput& /*input*/) {}
    virtual void drawOverlay(ToolContext& /*context*/, ViewportOverlay& /*overlay*/) {}
    // The tool's section of the Tool Settings panel.
    virtual void drawSettings(EditorContext& /*editor*/) {}
};

} // namespace rm::editor
