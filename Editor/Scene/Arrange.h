// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/Arrange.h
//  Description: Arranging objects in the world: move, align, distribute, drop to the ground, copy, and snapping to other objects.
// =====================================================================================================================
#pragma once

#include "Editor/Commands/Command.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Core/Guid.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rm
{
class GameObject;
class Scene;
} // namespace rm

namespace rm::editor
{

struct EditorContext;

enum class Axis : uint8_t
{
    X,
    Y,
    Z,
};

enum class AlignTo : uint8_t
{
    Min,
    Centre,
    Max,
};

// The objects and everything below them.
[[nodiscard]] std::unordered_set<Guid> withDescendants(Scene& scene, std::span<const Guid> roots);

// The world box around the object and everything below it; empty when none of it draws anything.
[[nodiscard]] std::optional<WorldBox> subtreeBox(const GameObject& object, const ResourceRegistry& resources);

// Moves each object by its world offset (folders have no position and are skipped). Null when nothing moves.
[[nodiscard]] std::unique_ptr<ICommand> moveObjectsCommand(EditorContext& editor,
                                                           std::span<const std::pair<Guid, glm::vec3>> offsets,
                                                           std::string name);

// Sets the position and rotation of a transform-having object so its world matrix becomes `world`; null for a folder
// or a missing object. Always changes both properties, so the frames of a drag merge into one undo step.
[[nodiscard]] std::unique_ptr<ICommand> setWorldMatrixCommand(EditorContext& editor, const Guid& object,
                                                              const glm::mat4& world);

// Moves the roots so their boxes line up with the active object's box on `axis` (the first root when the active one is
// not among them). Null with fewer than two roots with boxes, or when they already line up.
[[nodiscard]] std::unique_ptr<ICommand> alignCommand(EditorContext& editor, std::span<const Guid> roots,
                                                     const Guid& active, Axis axis, AlignTo to);

// Spreads the roots along `axis` with equal gaps between their boxes; the outermost two stay. Null with fewer than three.
[[nodiscard]] std::unique_ptr<ICommand> distributeCommand(EditorContext& editor, std::span<const Guid> roots,
                                                          Axis axis);

// Lowers or raises each root until the bottom of its box rests on the highest surface below it (the ground at height
// 0 when there is none).
[[nodiscard]] std::unique_ptr<ICommand> dropToGroundCommand(EditorContext& editor, std::span<const Guid> roots);

// Adds, to `commands`, a command that copies the roots and one that moves the copies by `delta`, a transform in world
// space applied to each copy's world matrix. The copies' GUIDs are appended to `copies` in the roots' order.
void appendCopyCommands(EditorContext& editor, std::span<const Guid> roots, const glm::mat4& delta,
                        const std::string& name, std::vector<std::unique_ptr<ICommand>>& commands,
                        std::vector<Guid>& copies);

// Where a copy of the roots goes to stand beside them: along the world X or Z axis the camera's right points most
// towards, by the size of the roots' box so the boxes touch.
[[nodiscard]] glm::vec3 besideOffset(EditorContext& editor, std::span<const Guid> roots);

// What snapping a moving box to the boxes around it changes.
struct ObjectSnap
{
    glm::vec3 offset{0.0f};       // to add to the moving box
    std::vector<WorldBox> matched; // the boxes whose faces it meets or lines up with
};

// For each axis, the smallest move (at most `threshold` metres) that makes a face of `moving` touch or line up with a
// face of a box in `others` that is next to it on the other two axes; zero for an axis without one.
[[nodiscard]] ObjectSnap snapToObjects(const WorldBox& moving, std::span<const WorldBox> others, float threshold);

} // namespace rm::editor