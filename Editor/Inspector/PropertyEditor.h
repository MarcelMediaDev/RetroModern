// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/PropertyEditor.h
//  Description: Draws the inspector's editor for one property, generated from its metadata, over one or more
//               instances of a type (the same component of every selected object, or a sky or fog setting). A change
//               is validated on every instance and made by one undoable step.
// =====================================================================================================================

#pragma once

#include "Editor/Assets/AssetCatalog.h"
#include "Editor/Commands/SceneCommands.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>

namespace rm
{
struct PropertyInfo;
struct TypeInfo;
} // namespace rm

namespace rm::editor
{

class CommandHistory;

class PropertyEditor
{
public:
    // The command that makes `change` on instance `index` of the targets passed to draw().
    using MakeCommand = std::function<std::unique_ptr<ICommand>(std::size_t index, PropertyChange change)>;

    explicit PropertyEditor(CommandHistory& history);

    // Forgets the Euler angles typed and the refused change; call when the edited instances change.
    void reset();

    // Opens the two-column table property rows go into; draw rows only when it returns true, then call endRows().
    [[nodiscard]] static bool beginRows(const char* id);
    static void endRows();
    // Starts a row with this label; the value column follows.
    static void beginRow(const std::string& label, const std::string& tooltip);

    // A row for `property` of `type` on every pointer in `targets` (instances of `type`). The last target's value is
    // shown; when the others differ the value is dimmed and a change sets it on all of them (vectors: only the edited
    // components). `key` tells Euler angle caches apart, e.g. "Transform.rotation".
    void draw(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
              const MakeCommand& makeCommand, const std::string& key);
    // A row for a GUID `property` whose value is picked from `choices`, or dropped on it from the Asset Browser as a
    // drag payload of `payloadType` holding a Guid. `nameOf` names the current value.
    void drawChoice(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
                    const MakeCommand& makeCommand, std::span<const ResourceChoice> choices,
                    const std::function<std::string(const Guid&)>& nameOf, const char* payloadType);
    // Why the last change of `type` was refused, if it was.
    void drawRefusal(const TypeInfo& type) const;
    // Ends a continuous edit once no widget is held any more; call once per frame after drawing.
    void endFrame();

private:
    void apply(const TypeInfo& type, const PropertyInfo& property, std::span<void* const> targets,
               const PropertyValue& shown, const PropertyValue& edited, const MakeCommand& makeCommand);

    CommandHistory& m_history;
    // Euler angles in degrees as last typed, per key, so a rotation shows the numbers the user entered instead of
    // an equivalent set recomputed from the quaternion.
    std::unordered_map<std::string, glm::vec3> m_eulerDegrees;
    std::string m_errorType;
    std::string m_error;
    // A change was made since the widgets were last all released.
    bool m_editing = false;
};

} // namespace rm::editor
