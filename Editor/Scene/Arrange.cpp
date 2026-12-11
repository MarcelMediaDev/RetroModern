// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/Arrange.cpp
//  Description: Implementation of the arrange operations.
// =====================================================================================================================
#include "Editor/Scene/Arrange.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Commands/CommandGroup.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Scene/Duplicate.h"
#include "Editor/Viewport/Gizmo.h"
#include "Engine/Scene/GameObject.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

namespace rm::editor
{

namespace
{

constexpr float kMinMove = 1.0e-5f;
constexpr float kFootprintInset = 0.05f; // of the box's size, for the extra drop samples

struct Item
{
    Guid id;
    WorldBox box;
};

glm::vec3 centreOf(const WorldBox& box)
{
    return (box.min + box.max) * 0.5f;
}

int index(Axis axis)
{
    return static_cast<int>(axis);
}

// The roots that are objects with a transform and draw something, with their boxes.
std::vector<Item> itemsOf(EditorContext& editor, std::span<const Guid> roots)
{
    std::vector<Item> items;
    for (const Guid& id : roots)
    {
        const GameObject object = editor.scene.findByGuid(id);
        if (!object.isValid() || object.isFolder())
        {
            continue;
        }
        if (const std::optional<WorldBox> box = subtreeBox(object, editor.resources))
        {
            items.push_back({id, *box});
        }
    }
    return items;
}

void collect(const GameObject& object, std::unordered_set<Guid>& into)
{
    into.insert(object.guid());
    for (const GameObject& child : object.children())
    {
        collect(child, into);
    }
}

// The position and rotation `object` gets when its world matrix becomes `world`.
TransformComponent movedTransform(const GameObject& original, const glm::mat4& world)
{
    const GameObject parent = original.parent();
    const glm::mat4 parentWorld = parent.isValid() ? parent.worldMatrix() : glm::mat4(1.0f);
    const TransformComponent before = original.getTransform();
    const TransformComponent moved = applyGizmo(before, parentWorld, world, GizmoOperation::Move);
    return applyGizmo(moved, parentWorld, world, GizmoOperation::Rotate);
}

std::unique_ptr<ICommand> setTransform(EditorContext& editor, const Guid& id, const TransformComponent& before,
                                       const TransformComponent& after)
{
    return std::make_unique<SetPropertiesCommand>(editor.scene, editor.components, id, "Transform",
                                                  std::vector{PropertyChange{"position", before.position, after.position},
                                                              PropertyChange{"rotation", before.rotation, after.rotation}});
}

std::unique_ptr<ICommand> single(std::vector<std::unique_ptr<ICommand>> commands, std::string name)
{
    if (commands.empty())
    {
        return nullptr;
    }
    if (commands.size() == 1)
    {
        return std::move(commands.front());
    }
    return std::make_unique<CommandGroup>(std::move(name), std::move(commands));
}

} // namespace

std::unordered_set<Guid> withDescendants(Scene& scene, std::span<const Guid> roots)
{
    std::unordered_set<Guid> all;
    for (const Guid& id : roots)
    {
        if (const GameObject object = scene.findByGuid(id); object.isValid())
        {
            collect(object, all);
        }
    }
    return all;
}

std::optional<WorldBox> subtreeBox(const GameObject& object, const ResourceRegistry& resources)
{
    std::optional<WorldBox> result = objectWorldBox(object, resources);
    for (const GameObject& child : object.children())
    {
        if (const std::optional<WorldBox> inner = subtreeBox(child, resources))
        {
            result = result ? WorldBox{glm::min(result->min, inner->min), glm::max(result->max, inner->max)} : *inner;
        }
    }
    return result;
}

std::unique_ptr<ICommand> moveObjectsCommand(EditorContext& editor,
                                             std::span<const std::pair<Guid, glm::vec3>> offsets, std::string name)
{
    std::vector<std::unique_ptr<ICommand>> commands;
    for (const auto& [id, offset] : offsets)
    {
        const GameObject object = editor.scene.findByGuid(id);
        if (!object.isValid() || object.isFolder() || glm::length(offset) < kMinMove)
        {
            continue;
        }
        const TransformComponent before = object.getTransform();
        const TransformComponent after = movedTransform(object, glm::translate(glm::mat4(1.0f), offset) * object.worldMatrix());
        commands.push_back(std::make_unique<SetPropertiesCommand>(
            editor.scene, editor.components, id, "Transform",
            std::vector{PropertyChange{"position", before.position, after.position}}));
    }
    return single(std::move(commands), std::move(name));
}

std::unique_ptr<ICommand> setWorldMatrixCommand(EditorContext& editor, const Guid& id, const glm::mat4& world)
{
    const GameObject object = editor.scene.findByGuid(id);
    if (!object.isValid() || object.isFolder())
    {
        return nullptr;
    }
    return setTransform(editor, id, object.getTransform(), movedTransform(object, world));
}

std::unique_ptr<ICommand> alignCommand(EditorContext& editor, std::span<const Guid> roots, const Guid& active,
                                       Axis axis, AlignTo to)
{
    const std::vector<Item> items = itemsOf(editor, roots);
    if (items.size() < 2)
    {
        return nullptr;
    }
    const auto reference = std::ranges::find(items, active, &Item::id);
    const WorldBox& target = (reference != items.end() ? *reference : items.front()).box;
    const int a = index(axis);
    const auto position = [&](const WorldBox& box)
    {
        switch (to)
        {
        case AlignTo::Min:
            return box.min[a];
        case AlignTo::Centre:
            return centreOf(box)[a];
        case AlignTo::Max:
            return box.max[a];
        }
        return box.min[a];
    };
    std::vector<std::pair<Guid, glm::vec3>> offsets;
    for (const Item& item : items)
    {
        glm::vec3 offset{0.0f};
        offset[a] = position(target) - position(item.box);
        offsets.emplace_back(item.id, offset);
    }
    return moveObjectsCommand(editor, offsets, "Align Objects");
}

std::unique_ptr<ICommand> distributeCommand(EditorContext& editor, std::span<const Guid> roots, Axis axis)
{
    std::vector<Item> items = itemsOf(editor, roots);
    if (items.size() < 3)
    {
        return nullptr;
    }
    const int a = index(axis);
    std::ranges::sort(items, [a](const Item& left, const Item& right)
                      { return centreOf(left.box)[a] < centreOf(right.box)[a]; });
    float occupied = 0.0f;
    float lowest = std::numeric_limits<float>::max();
    float highest = std::numeric_limits<float>::lowest();
    for (const Item& item : items)
    {
        occupied += item.box.max[a] - item.box.min[a];
        lowest = std::min(lowest, item.box.min[a]);
        highest = std::max(highest, item.box.max[a]);
    }
    const float gap = (highest - lowest - occupied) / static_cast<float>(items.size() - 1);
    std::vector<std::pair<Guid, glm::vec3>> offsets;
    float next = items.front().box.min[a];
    for (const Item& item : items)
    {
        glm::vec3 offset{0.0f};
        offset[a] = next - item.box.min[a];
        offsets.emplace_back(item.id, offset);
        next += item.box.max[a] - item.box.min[a] + gap;
    }
    return moveObjectsCommand(editor, offsets, "Distribute Objects");
}

std::unique_ptr<ICommand> dropToGroundCommand(EditorContext& editor, std::span<const Guid> roots)
{
    const std::vector<Item> items = itemsOf(editor, roots);
    const std::unordered_set<Guid> ignored = withDescendants(editor.scene, roots);
    std::vector<std::pair<Guid, glm::vec3>> offsets;
    for (const Item& item : items)
    {
        // The middle and the four corners of the footprint; the object comes to rest on the highest thing under any.
        const glm::vec3 size = item.box.max - item.box.min;
        const glm::vec3 centre = centreOf(item.box);
        const glm::vec2 inset(size.x * (0.5f - kFootprintInset), size.z * (0.5f - kFootprintInset));
        float support = std::numeric_limits<float>::lowest();
        for (const glm::vec2 point : {glm::vec2(0.0f), glm::vec2(inset.x, inset.y), glm::vec2(-inset.x, inset.y),
                                      glm::vec2(inset.x, -inset.y), glm::vec2(-inset.x, -inset.y)})
        {
            const Ray ray{.origin = {centre.x + point.x, item.box.min.y + 0.01f, centre.z + point.y},
                          .direction = {0.0f, -1.0f, 0.0f}};
            if (const std::optional<SurfacePick> pick = pickSurface(editor.scene, editor.resources, ray, ignored))
            {
                support = std::max(support, pick->hit.point.y);
            }
        }
        if (support == std::numeric_limits<float>::lowest())
        {
            support = 0.0f;
        }
        offsets.emplace_back(item.id, glm::vec3(0.0f, support - item.box.min.y, 0.0f));
    }
    return moveObjectsCommand(editor, offsets, "Drop to Ground");
}

void appendCopyCommands(EditorContext& editor, std::span<const Guid> roots, const glm::mat4& delta,
                        const std::string& name, std::vector<std::unique_ptr<ICommand>>& commands,
                        std::vector<Guid>& copies)
{
    DuplicatedObjects made = duplicateObjects(editor.scene, roots, editor.components, editor.geometry, editor.terrains);
    commands.push_back(
        std::make_unique<CreateObjectsCommand>(editor.scene, editor.components, std::move(made.text), name));
    for (std::size_t i = 0; i < roots.size() && i < made.roots.size(); ++i)
    {
        copies.push_back(made.roots[i]);
        const GameObject original = editor.scene.findByGuid(roots[i]);
        if (!original.isValid() || original.isFolder() || delta == glm::mat4(1.0f))
        {
            continue;
        }
        const TransformComponent before = original.getTransform();
        const TransformComponent after = movedTransform(original, delta * original.worldMatrix());
        if (after.position != before.position || after.rotation != before.rotation)
        {
            commands.push_back(setTransform(editor, made.roots[i], before, after));
        }
    }
}

glm::vec3 besideOffset(EditorContext& editor, std::span<const Guid> roots)
{
    std::optional<WorldBox> box;
    for (const Item& item : itemsOf(editor, roots))
    {
        box = box ? WorldBox{glm::min(box->min, item.box.min), glm::max(box->max, item.box.max)} : item.box;
    }
    if (!box)
    {
        return glm::vec3(0.0f);
    }
    const Camera& camera = editor.camera.camera();
    const glm::vec3 right = glm::inverse(camera.viewMatrix())[0];
    const bool alongX = std::abs(right.x) >= std::abs(right.z);
    glm::vec3 offset{0.0f};
    if (alongX)
    {
        offset.x = (right.x >= 0.0f ? 1.0f : -1.0f) * (box->max.x - box->min.x);
    }
    else
    {
        offset.z = (right.z >= 0.0f ? 1.0f : -1.0f) * (box->max.z - box->min.z);
    }
    return offset;
}

ObjectSnap snapToObjects(const WorldBox& moving, std::span<const WorldBox> others, float threshold)
{
    ObjectSnap result;
    for (int axis = 0; axis < 3; ++axis)
    {
        float best = threshold + 1.0f;
        const WorldBox* bestBox = nullptr;
        for (const WorldBox& other : others)
        {
            bool beside = true; // overlaps (or nearly) on the other two axes, so it is a neighbour, not a far-off box
            for (int axis2 = 0; axis2 < 3; ++axis2)
            {
                if (axis2 != axis &&
                    (moving.max[axis2] < other.min[axis2] - threshold || moving.min[axis2] > other.max[axis2] + threshold))
                {
                    beside = false;
                }
            }
            if (!beside)
            {
                continue;
            }
            for (const float move : {other.max[axis] - moving.min[axis], other.min[axis] - moving.max[axis],
                                     other.min[axis] - moving.min[axis], other.max[axis] - moving.max[axis]})
            {
                if (std::abs(move) < std::abs(best))
                {
                    best = move;
                    bestBox = &other;
                }
            }
        }
        if (bestBox != nullptr && std::abs(best) <= threshold)
        {
            result.offset[axis] = best;
            result.matched.push_back(*bestBox);
        }
    }
    return result;
}

} // namespace rm::editor